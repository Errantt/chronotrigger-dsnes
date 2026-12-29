/*
 * movie_neural.m: the wide net as a Core ML model, for the Neural Engine. A GPU does one thing at a time: while it works on the
 * net it draws no picture, and on a phone that is long enough for one or two to be late. The Neural Engine is beside it.
 *
 * Core ML takes a model as a file. It is written here from the weights the graph uses, by the format's own rules (Apple's
 * coremltools has them: Model.proto, FeatureTypes.proto and NeuralNetwork.proto), so there is one set of weights and no other
 * tool to build with. The Neural Engine works in 16 bits. What it makes of a frame is within a third of one step of 255 of what
 * the graph makes of it in 32.
 */
#import <CoreML/CoreML.h>
#import <CoreVideo/CoreVideo.h>
#include "movie/movie_gpu.h"
#include "movie/movie_neural.h"
#include <time.h>

enum { IN = MOVIE_GPU_INPUTS, OUT = MOVIE_GPU_OUTPUTS, LAYERS = MOVIE_GPU_LAYERS };
/* Slower than this and it is not the Neural Engine that has it. */
#define SLOWEST_MS 30.0

/* ---- the file ---- */
/* A message is fields one after the other: a number, or so many bytes, which may be a message again. */
static void add_number(NSMutableData *to, uint64_t v)
{
    do {
        uint8_t byte = (v & 127) | (v > 127 ? 128 : 0);
        [to appendBytes:&byte length:1];
        v >>= 7;
    } while (v);
}

static void add_int(NSMutableData *to, int field, uint64_t v)
{
    add_number(to, (uint64_t)field << 3);
    add_number(to, v);
}

static void add_bytes(NSMutableData *to, int field, NSData *bytes)
{
    add_number(to, (uint64_t)field << 3 | 2);
    add_number(to, bytes.length);
    [to appendData:bytes];
}

static void add_text(NSMutableData *to, int field, NSString *text)
{
    add_bytes(to, field, [text dataUsingEncoding:NSUTF8StringEncoding]);
}

static void add_ints(NSMutableData *to, int field, int count, const int *v)
{
    NSMutableData *all = [NSMutableData data];

    for (int n = 0; n < count; n++) {
        add_number(all, (uint64_t)v[n]);
    }
    add_bytes(to, field, all);
}

static void add_weights(NSMutableData *to, int field, const float *v, size_t count)
{
    enum { FLOAT16_VALUE = 2 };
    NSMutableData *halves = [NSMutableData dataWithLength:count * sizeof(__fp16)], *weights = [NSMutableData data];
    __fp16 *half = halves.mutableBytes;

    for (size_t n = 0; n < count; n++) {
        half[n] = (__fp16)v[n];
    }
    add_bytes(weights, FLOAT16_VALUE, halves);
    add_bytes(to, field, weights);
}

/* What goes in or comes out: an array of 16-bit numbers, a picture for each channel. */
static NSData *feature(NSString *name, int channels, int h, int w)
{
    enum { NAME = 1, TYPE = 3, ARRAY = 5, SHAPE = 1, DATA_TYPE = 2, FLOAT16 = 65552 };
    NSMutableData *array = [NSMutableData data], *type = [NSMutableData data], *made = [NSMutableData data];

    add_ints(array, SHAPE, 3, (const int[]){ channels, h, w });
    add_int(array, DATA_TYPE, FLOAT16);
    add_bytes(type, ARRAY, array);
    add_text(made, NAME, name);
    add_bytes(made, TYPE, type);
    return made;
}

enum { CONVOLUTION = 100, ACTIVATION = 130, ADD = 230 };
static NSString *add_layer(NSMutableData *net, NSString *name, NSArray<NSString *> *from, int kind, NSData *what)
{
    enum { NAME = 1, FROM = 2, TO = 3, NET_LAYERS = 1 };
    NSMutableData *layer = [NSMutableData data];

    add_text(layer, NAME, name);
    for (NSString *one in from) {
        add_text(layer, FROM, one);
    }
    add_text(layer, TO, name);
    add_bytes(layer, kind, what);
    add_bytes(net, NET_LAYERS, layer);
    return name;
}

static NSData *convolution(const float *weights, const float *biases, int in, int out)
{
    enum { OUT_CHANNELS = 1, IN_CHANNELS = 2, GROUPS = 10, KERNEL = 20, STRIDE = 30, DILATION = 40, SAME = 51, HAS_BIAS = 70, WEIGHTS = 90, BIAS = 91 };
    NSMutableData *made = [NSMutableData data];
    size_t count = (size_t)9 * in * out;
    float *turned = malloc(count * sizeof *turned);

    /* the graph's go down, across, in, out: the file's out, in, down, across */
    for (int o = 0; turned && o < out; o++) {
        for (int i = 0; i < in; i++) {
            for (int k = 0; k < 9; k++) {
                turned[(o * in + i) * 9 + k] = weights[(k * in + i) * out + o];
            }
        }
    }
    if (!turned) {
        return nil;
    }
    add_int(made, OUT_CHANNELS, out);
    add_int(made, IN_CHANNELS, in);
    add_int(made, GROUPS, 1);
    add_ints(made, KERNEL, 2, (const int[]){ 3, 3 });
    add_ints(made, STRIDE, 2, (const int[]){ 1, 1 });
    add_ints(made, DILATION, 2, (const int[]){ 1, 1 });
    add_bytes(made, SAME, [NSData data]);
    add_int(made, HAS_BIAS, 1);
    add_weights(made, WEIGHTS, turned, count);
    add_weights(made, BIAS, biases, out);
    free(turned);
    return made;
}

static NSData *model_file(const float *weights, int channels, int w, int h)
{
    enum { VERSION = 1, DESCRIPTION = 2, NETWORK = 500, INPUT = 1, OUTPUT = 10, RELU = 10, IOS_16 = 7 };
    NSMutableData *net = [NSMutableData data], *description = [NSMutableData data], *file = [NSMutableData data], *relu = [NSMutableData data];
    NSString *t = @"dots", *skip = nil;

    add_bytes(relu, RELU, [NSData data]);
    for (int layer = 0; layer < LAYERS; layer++) {
        int in = layer ? channels : IN, out = layer == LAYERS - 1 ? OUT : channels;
        const float *biases = weights + (size_t)9 * in * out;
        NSData *what = convolution(weights, biases, in, out);

        if (!what) {
            return nil;
        }
        weights = biases + out;
        t = add_layer(net, layer == LAYERS - 1 ? @"picture" : [NSString stringWithFormat:@"layer%d", layer], @[t], CONVOLUTION, what);
        if (!layer) {
            skip = t;
        } else if (layer < LAYERS - 2) {
            t = add_layer(net, [NSString stringWithFormat:@"kept%d", layer], @[t], ACTIVATION, relu);
        } else if (layer == LAYERS - 2) {
            t = add_layer(net, @"both", @[t, skip], ADD, [NSData data]);
        }
    }
    add_bytes(description, INPUT, feature(@"dots", IN, h, w));
    add_bytes(description, OUTPUT, feature(@"picture", OUT, h, w));
    add_int(file, VERSION, IOS_16);
    add_bytes(file, DESCRIPTION, description);
    add_bytes(file, NETWORK, net);
    return file;
}

/* ---- the model ---- */
API_AVAILABLE(macos(13.0), ios(16.0))
@interface FilmModel : NSObject {
@public
    MLModel *model;
    MLDictionaryFeatureProvider *dots;
    MLPredictionOptions *options;
    CVPixelBufferRef input, output;     /* the Neural Engine's own memory: a picture for each channel, one below the other */
    MLMultiArray *picture;
    int w, h;
}
@end
@implementation FilmModel
- (void)dealloc
{
    CVPixelBufferRelease(input);
    CVPixelBufferRelease(output);
}
@end

API_AVAILABLE(macos(13.0), ios(16.0))
static MLMultiArray *array_of(int channels, int h, int w, CVPixelBufferRef *buffer)
{
    NSDictionary *shared = @{ (id)kCVPixelBufferIOSurfacePropertiesKey: @{} };

    if (CVPixelBufferCreate(NULL, w, channels * h, kCVPixelFormatType_OneComponent16Half, (__bridge CFDictionaryRef)shared, buffer) != kCVReturnSuccess) {
        *buffer = NULL;
        return nil;
    }
    return [[MLMultiArray alloc] initWithPixelBuffer:*buffer shape:@[@(channels), @(h), @(w)]];
}

typedef float Four __attribute__((vector_size(16), aligned(4), may_alias));     /* four numbers worked on together */
typedef __fp16 Halves __attribute__((vector_size(8), aligned(2), may_alias));

static inline void turn(Four a[4])
{
    Four low = __builtin_shufflevector(a[0], a[1], 0, 4, 1, 5), high = __builtin_shufflevector(a[0], a[1], 2, 6, 3, 7);
    Four low_next = __builtin_shufflevector(a[2], a[3], 0, 4, 1, 5), high_next = __builtin_shufflevector(a[2], a[3], 2, 6, 3, 7);

    a[0] = __builtin_shufflevector(low, low_next, 0, 1, 4, 5);
    a[1] = __builtin_shufflevector(low, low_next, 2, 3, 6, 7);
    a[2] = __builtin_shufflevector(high, high_next, 0, 1, 4, 5);
    a[3] = __builtin_shufflevector(high, high_next, 2, 3, 6, 7);
}

/* The net has its numbers a picture for each of a dot's, the frames theirs a dot after the other: both go over in squares of
   four. The width is a multiple of it, and so are both counts. */
bool movie_neural_run(void *model, const float *input, float *output)
{
    if (@available(macOS 13.0, iOS 16.0, *)) {
        @autoreleasepool {
            FilmModel *f = (__bridge FilmModel *)model;
            const int w = f->w, h = f->h;
            id<MLFeatureProvider> made;
            NSError *error = nil;

            if (CVPixelBufferLockBaseAddress(f->input, 0) != kCVReturnSuccess) {
                return false;
            }
            size_t row = CVPixelBufferGetBytesPerRow(f->input);
            char *to = CVPixelBufferGetBaseAddress(f->input);
            for (int y = 0; y < h; y++) {
                for (int c = 0; c < IN; c += 4) {
                    char *line = to + (size_t)(c * h + y) * row;
                    const float *from = input + (size_t)y * w * IN + c;

                    for (int x = 0; x < w; x += 4, from += 4 * IN, line += sizeof(Halves)) {
                        Four a[4] = { *(const Four *)from, *(const Four *)(from + IN), *(const Four *)(from + 2 * IN), *(const Four *)(from + 3 * IN) };

                        turn(a);
                        for (int n = 0; n < 4; n++) {
                            *(Halves *)(line + (size_t)(n * h) * row) = __builtin_convertvector(a[n], Halves);
                        }
                    }
                }
            }
            CVPixelBufferUnlockBaseAddress(f->input, 0);
            @try {
                made = [f->model predictionFromFeatures:f->dots options:f->options error:&error];
            } @catch (NSException *thrown) {
                NSLog(@"Film Neural Engine execution failed: %@", thrown.reason);
                return false;
            }
            /* it is to be written where it was asked to be */
            if ([made featureValueForName:@"picture"].multiArrayValue != f->picture ||
                CVPixelBufferLockBaseAddress(f->output, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess) {
                NSLog(@"Film Neural Engine execution failed: %@", error);
                return false;
            }
            row = CVPixelBufferGetBytesPerRow(f->output);
            to = CVPixelBufferGetBaseAddress(f->output);
            for (int y = 0; y < h; y++) {
                for (int c = 0; c < OUT; c += 4) {
                    const char *line = to + (size_t)(c * h + y) * row;
                    float *dot = output + (size_t)y * w * OUT + c;

                    for (int x = 0; x < w; x += 4, dot += 4 * OUT, line += sizeof(Halves)) {
                        Four a[4];

                        for (int n = 0; n < 4; n++) {
                            a[n] = __builtin_convertvector(*(const Halves *)(line + (size_t)(n * h) * row), Four);
                        }
                        turn(a);
                        for (int n = 0; n < 4; n++) {
                            *(Four *)(dot + n * OUT) = a[n];
                        }
                    }
                }
            }
            CVPixelBufferUnlockBaseAddress(f->output, kCVPixelBufferLock_ReadOnly);
            return true;
        }
    }
    return false;
}

/* Core ML may read a model again whenever it likes, so what it compiled is put where it can stay, in place of the last one. */
static NSURL *settled(NSURL *compiled, int channels)
{
    NSFileManager *files = NSFileManager.defaultManager;
    NSURL *caches = [files URLForDirectory:NSCachesDirectory inDomain:NSUserDomainMask appropriateForURL:nil create:YES error:NULL];
    NSURL *to = [caches URLByAppendingPathComponent:[NSString stringWithFormat:@"chrono-trigger-film-%d.mlmodelc", channels]];

    if (!compiled || !to) {
        return compiled;
    }
    [files removeItemAtURL:to error:NULL];
    return [files moveItemAtURL:compiled toURL:to error:NULL] ? to : compiled;
}

void *movie_neural_new(const float *weights, int channels, int w, int h)
{
#if TARGET_OS_SIMULATOR
    (void)weights, (void)channels, (void)w, (void)h;
    return NULL;
#else
    if (@available(macOS 13.0, iOS 16.0, *)) {
        @autoreleasepool {
            NSError *error = nil;
            NSString *name = [NSString stringWithFormat:@"%@.mlmodel", [NSUUID UUID].UUIDString];
            NSURL *file = [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:name]], *compiled = nil;
            FilmModel *f = [FilmModel new];
            MLMultiArray *in;
            void *made = NULL;

            f->w = w;
            f->h = h;
            in = array_of(IN, h, w, &f->input);
            f->picture = array_of(OUT, h, w, &f->output);
            if (!in || !f->picture) {
                return NULL;
            }
            @try {
                if ([model_file(weights, channels, w, h) writeToURL:file atomically:NO]) {
                    compiled = settled([MLModel compileModelAtURL:file error:&error], channels);
                }
                if (compiled) {
                    MLModelConfiguration *on = [MLModelConfiguration new];

                    on.computeUnits = MLComputeUnitsCPUAndNeuralEngine;
                    f->model = [MLModel modelWithContentsOfURL:compiled configuration:on error:&error];
                }
                if (f->model) {
                    f->dots = [[MLDictionaryFeatureProvider alloc] initWithDictionary:@{ @"dots": in } error:&error];
                    f->options = [MLPredictionOptions new];
                    f->options.outputBackings = @{ @"picture": f->picture };
                    made = (__bridge_retained void *)f;
                }
            } @catch (NSException *thrown) {
                NSLog(@"Film Neural Engine setup failed: %@", thrown.reason);
            }
            [NSFileManager.defaultManager removeItemAtURL:file error:NULL];
            if (made) {
                float *dots = calloc((size_t)w * h * IN, sizeof *dots), *picture = malloc((size_t)w * h * OUT * sizeof *picture);
                double ms = SLOWEST_MS;
                bool ran = dots && picture;

                /* the first run gets it ready: of the next three the fastest says what has it */
                for (int n = 0; n < 4 && ran; n++) {
                    uint64_t from = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
                    double took;

                    ran = movie_neural_run(made, dots, picture);
                    took = (double)(clock_gettime_nsec_np(CLOCK_UPTIME_RAW) - from) / 1e6;
                    if (n && took < ms) {
                        ms = took;
                    }
                }
                free(dots);
                free(picture);
                if (ran && ms < SLOWEST_MS) {
                    return made;
                }
                movie_neural_free(made);
            } else {
                NSLog(@"Film Neural Engine setup failed: %@", error);
            }
        }
    }
    return NULL;
#endif
}

void movie_neural_free(void *model)
{
    if (model) {
        CFRelease(model);
    }
}
