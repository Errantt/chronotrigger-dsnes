#!/bin/sh
# Run from native/ct. An optional directory contains c96.bin and c160.bin.
set -eu
dir=${1:-"$PWD/models"}
out=$(mktemp -d)
trap 'rm -f "$out/gpu.o" "$out/neural.o" "$out/play"; rmdir "$out"' EXIT
cc -O3 -fobjc-arc -Isrc "-DMODEL_DIR=\"$dir/\"" -c src/movie/movie_gpu.m -o "$out/gpu.o"
cc -O3 -fobjc-arc -Isrc -c src/movie/movie_neural.m -o "$out/neural.o"
cc -O3 -Wall -Wextra -DCT_MOVIE_GPU -Isrc -I../../../nativeshvc/include tests/movie_playback.c \
    src/movie/movie_frame.c src/movie/movie_net.c src/movie/movie_motion.c src/movie/movie_smooth.c \
    src/movie/movie_stream.c "$out/gpu.o" "$out/neural.o" -framework Metal -framework MetalPerformanceShaders -framework MetalPerformanceShadersGraph \
    -framework CoreML -framework CoreVideo -framework Foundation -o "$out/play"
cd assets
for width in 160 96; do
    echo "width $width"
    "$out/play" "$width"
done
