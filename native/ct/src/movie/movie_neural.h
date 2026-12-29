#pragma once

#include <stdbool.h>

/* The wide net on Apple's Neural Engine, which takes nothing from the GPU that draws the picture. The weights are the
   graph's (movie_gpu.m): of each layer its 3 x 3 x in x out numbers, then its biases. NULL where there is no Neural Engine,
   or it is not fast enough. */
void *movie_neural_new(const float *weights, int channels, int w, int h);
/* From and to numbers a dot, as movie_gpu.h has them. False: it could not, and `output` is of no use. */
bool movie_neural_run(void *model, const float *input, float *output);
void movie_neural_free(void *model);
