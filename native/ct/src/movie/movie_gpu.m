#import <MetalPerformanceShadersGraph/MetalPerformanceShadersGraph.h>
#include "movie/movie_gpu.h"
#include "movie/movie_neural.h"

#define MODEL(width) __asm__(".section __TEXT,__const\n.p2align 4\n_ct" #width ":\n" \
    ".incbin \"" MODEL_DIR "c" #width ".bin\"\n_ct" #width "_end:\n.text"); \
    extern const unsigned char ct##width[], ct##width##_end[]
MODEL(96);
MODEL(160);

@interface FilmGraph : NSObject {
@public
    MPSGraph *graph;
    id<MTLCommandQueue> queue;
    id<MTLBuffer> input, output;
    MPSGraphTensorDataDictionary *feeds, *results;
    NSData *data;                       /* the weights */
    int w, h, channels;
    void *neural;                       /* the same net on the Neural Engine, where there is one: the graph is then not made */
}
@end
@implementation FilmGraph
- (void)dealloc
{
    movie_neural_free(neural);
}
@end

enum { HEAD = 4 + 3 * sizeof(uint32_t), IN = MOVIE_GPU_INPUTS, OUT = MOVIE_GPU_OUTPUTS, LAST = MOVIE_GPU_LAYERS-1 };

static const float *graph_run(FilmGraph *g)
{
    /* The graph's own run does not say when the device gave up, as iOS has it do for a game that has
       left the screen. The frame is then shown as the disc has it. */
    MPSCommandBuffer *work = [MPSCommandBuffer commandBufferFromCommandQueue:g->queue];
    [g->graph encodeToCommandBuffer:work feeds:g->feeds targetOperations:nil
                  resultsDictionary:g->results executionDescriptor:nil];
    id<MTLCommandBuffer> last = work.rootCommandBuffer;
    [last commit];
    [last waitUntilCompleted];
    if (last.status == MTLCommandBufferStatusCompleted) return g->output.contents;
    NSLog(@"Film GPU execution failed: %@", last.error);
    return NULL;
}

static bool graph_make(FilmGraph *g)
{
    const int w = g->w, h = g->h;
    NSUInteger width = g->channels, offset = HEAD;
    g->queue = [g->input.device newCommandQueue];
    if (!g->queue) return false;
    MPSGraph *graph = g->graph = [MPSGraph new];
    MPSGraphConvolution2DOpDescriptor *desc =
        [MPSGraphConvolution2DOpDescriptor descriptorWithStrideInX:1 strideInY:1
            dilationRateInX:1 dilationRateInY:1 groups:1 paddingLeft:1 paddingRight:1
            paddingTop:1 paddingBottom:1 paddingStyle:MPSGraphPaddingStyleExplicit
            dataLayout:MPSGraphTensorNamedDataLayoutNHWC weightsLayout:MPSGraphTensorNamedDataLayoutHWIO];
    MPSGraphTensor *x = [graph placeholderWithShape:@[@1,@(h),@(w),@(IN)] dataType:MPSDataTypeFloat32 name:nil];
    MPSGraphTensor *t = x, *skip = nil;
    for (int layer = 0; layer <= LAST; layer++) {
        NSUInteger ci = layer ? width : IN, co = layer == LAST ? OUT : width;
        NSUInteger size = 9*ci*co*sizeof(float);
        MPSGraphTensor *weights = [graph constantWithData:[g->data subdataWithRange:NSMakeRange(offset,size)]
            shape:@[@3,@3,@(ci),@(co)] dataType:MPSDataTypeFloat32];
        offset += size;
        MPSGraphTensor *bias = [graph constantWithData:[g->data subdataWithRange:NSMakeRange(offset,4*co)]
            shape:@[@(co)] dataType:MPSDataTypeFloat32];
        offset += 4*co;
        t = [graph convolution2DWithSourceTensor:t weightsTensor:weights descriptor:desc name:nil];
        t = [graph additionWithPrimaryTensor:t secondaryTensor:bias name:nil];
        if (!layer) skip = t;
        else if (layer < LAST-1) t = [graph reLUWithTensor:t name:nil];
        else if (layer == LAST-1) t = [graph additionWithPrimaryTensor:t secondaryTensor:skip name:nil];
    }
    g->feeds = @{x:[[MPSGraphTensorData alloc] initWithMTLBuffer:g->input shape:x.shape dataType:MPSDataTypeFloat32]};
    g->results = @{t:[[MPSGraphTensorData alloc] initWithMTLBuffer:g->output shape:t.shape dataType:MPSDataTypeFloat32]};
    /* Compile during movie setup so the first enhanced frame does not stall playback. */
    return graph_run(g) != NULL;
}

const float *movie_gpu_run(void *model)
{
    @autoreleasepool {
        FilmGraph *g = (__bridge FilmGraph *)model;
        @try {
            if (g->neural) {
                if (movie_neural_run(g->neural, g->input.contents, g->output.contents)) return g->output.contents;
                /* the GPU has it from here on */
                movie_neural_free(g->neural);
                g->neural = NULL;
                if (!graph_make(g)) return NULL;
            }
            return graph_run(g);
        } @catch (NSException *error) {
            NSLog(@"Film GPU execution failed: %@", error.reason);
            return NULL;
        }
    }
}

void *movie_gpu_new(int w, int h, unsigned expected, float **input)
{
    @autoreleasepool {
        @try {
            const unsigned char *start = expected == 96 ? ct96 : ct160;
            const unsigned char *end = expected == 96 ? ct96_end : ct160_end;
            NSData *data = [NSData dataWithBytesNoCopy:(void *)start length:end-start freeWhenDone:NO];
            uint32_t head[3];           /* channels, layers, inputs */
            if (data.length < HEAD || memcmp(data.bytes, "CT4F", 4)) return NULL;
            memcpy(head, (const char *)data.bytes + 4, sizeof head);
            if (head[0] != expected || head[1] != MOVIE_GPU_LAYERS || head[2] != IN) return NULL;
            NSUInteger width = expected;
            NSUInteger count = 9*width*(IN+(LAST-1)*width+OUT) + LAST*width+OUT;
            if (data.length != HEAD+count*sizeof(float)) return NULL;
            id<MTLDevice> device = MTLCreateSystemDefaultDevice();
            if (!device) return NULL;
            FilmGraph *g = [FilmGraph new];
            g->data = data;
            g->w = w;
            g->h = h;
            g->channels = (int)expected;
            g->input = [device newBufferWithLength:w*h*IN*sizeof(float) options:MTLResourceStorageModeShared];
            g->output = [device newBufferWithLength:w*h*OUT*sizeof(float) options:MTLResourceStorageModeShared];
            if (!g->input || !g->output) return NULL;
            g->neural = movie_neural_new((const float *)(start + HEAD), (int)expected, w, h);
            if (!g->neural && !graph_make(g)) return NULL;
            *input = g->input.contents;
            return (__bridge_retained void *)g;
        } @catch (NSException *error) {
            NSLog(@"Film GPU setup failed: %@", error.reason);
            return NULL;
        }
    }
}

void movie_gpu_free(void *model)
{
    if (model) CFRelease(model);
}
