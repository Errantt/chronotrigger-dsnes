#!/bin/bash
# build.sh: this fork's ready-made downloads for Windows and Linux (Batocera too), made on Windows in Git Bash. Nothing is published.
#
#   release/modernscript/build.sh OUT [data] [windows] [linux] [pack]      (none named: all four)
#
#   data      what the first start makes the game's data by (OUT/data), and what it has to come to; it stops if the setup's
#             converter and official-script/tools/patch_script.py do not give the same file
#   windows   the program, in OUT/windows        linux   the same for 64-bit Linux, in OUT/linux
#   pack      OUT/packed, looked through for game data, and the downloads in OUT/dist
#
# OUT/data/made has game data, for the tests. It is never packed.
#   env: US DS       the two ROMs; JP the Japanese one, for the data of those who set up 0.1.1 or before (setup.h)
#                   GCC       the folder with x86_64-w64-mingw32-gcc.exe and strip.exe
#        NSHVC       nativeshvc's folder        CMAKE_DIRS   the folders with cmake and ninja, with a colon between
#        LLVM        the folder with clang for Linux, first in the PATH for that build, and objcopy
#        TOOLCHAIN   CMake's toolchain file for Linux          VKINC    Vulkan's headers        DXC   dxc.exe
set -eu
OUT=$1; shift
ALL="${*:-data windows linux pack}"
want() { case " $ALL " in *" $1 "*) return 0;; *) return 1;; esac; }
die() { echo "build.sh: $*" >&2; exit 1; }
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../.." && pwd)
CT=$TREE/native/ct
VERSION=$(cat "$HERE/VERSION")          # this fork's own, not the original's that it is based on (release/VERSION)
NAME=ChronoTrigger-ModernScript-$VERSION
mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd); W=$(cygpath -m "$OUT")
OLD=$PATH
export PYTHONDONTWRITEBYTECODE=1

if want data; then
    D=$OUT/data
    mkdir -p "$D/o" "$D/made"
    python -I "$CT/setup/convert/patches.py" "$D/field_side_patches.c"
    export PATH="$GCC:$OLD"
    converter() {                       # (every object is written anew)
        printf '%s\0' "$CT"/setup/convert/*.c "$CT/setup/files.c" "$CT/setup/md5.c" "$CT/setup/tools/data_main.c" "$D/field_side_patches.c" \
            "$D/official_recipe.c" | xargs -0 -P 8 -I{} sh -c 'x86_64-w64-mingw32-gcc -std=gnu11 -O2 -ffp-contract=off -fno-tree-vectorize \
            -fno-tree-slp-vectorize -I"$1/src" -I"$1/setup/convert" -c "$2" -o "$3/$(basename "$2" .c).o"' sh "$CT" {} "$D/o"
        x86_64-w64-mingw32-gcc "$D"/o/*.o -o "$D/o/data.exe" -static -lm -lpthread
    }
    # first with an empty recipe, for the file that the real one takes from
    printf '#include "restored.h"\nconst u8 official_recipe[] = { 0, 0, 0, 0, 0, 0, 0, 0 };\nconst size_t official_recipe_bytes = 8;\n' > "$D/official_recipe.c"
    converter
    "$D/o/data.exe" "$US" - "$DS" "$D/made/plain.dat" plain > /dev/null
    rm -f "$D/made/official.dat"            # (it stops here too if a question leads elsewhere than in the SNES version: check_answers)
    python -I "$TREE/official-script/tools/patch_script.py" "$DS" "$D/made/plain.dat" "$D/made/official.dat" > "$D/script.log" || die "patch_script.py"
    tail -4 "$D/script.log"
    python -I "$TREE/official-script/tools/setup_recipe.py" "$DS" "$D/made/plain.dat" "$D/made/official.dat" "$D/official_recipe.c"
    converter
    MADE=$("$D/o/data.exe" "$US" - "$DS" "$D/made/game.dat")
    OLDER=$("$D/o/data.exe" "$US" "$JP" "$DS" "$D/made/game-japanese.dat")
    cmp "$D/made/official.dat" "$D/made/game.dat" || die "the setup's converter makes another game.dat than patch_script.py"
    printf '#define GAME_MD5 "%s"\n#define GAME_JAPANESE_MD5 "%s"\n' "$(echo "$MADE" | head -1 | cut -d' ' -f1)" "$(echo "$OLDER" | head -1 | cut -d' ' -f1)" > "$D/sums.h"
    grep -q "DS_TEXTS_MD5 \"$(echo "$MADE" | sed -n '2s/ .*//p')\"" "$CT/setup/setup.c" || die "setup.c has another DS_TEXTS_MD5"
    grep -q "DS_PICTURE_MD5 \"$(echo "$MADE" | sed -n '3s/ .*//p')\"" "$CT/setup/setup.c" || die "setup.c has another DS_PICTURE_MD5"
    cat "$D/sums.h"
    export PATH="$OLD"
fi

# (cmake's own last step, the shaders, needs a Mac or Linux: they are made here instead, once the program is linked)
program() {                             # the folder, the program in it, its renderer, cmake's options
    local to=$1 made=$2 render=$3; shift 3
    mkdir -p "$OUT/$to"
    cmake -S "$(cygpath -m "$CT")" -B "$W/$to" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$(cygpath -m "$NSHVC")" -DNSHVC_RENDER="$render" \
        -DCT_DATA=OFF -DCT_SETUP_DATA="$W/data" -DCT_VERSION="$VERSION" -DCMAKE_C_FLAGS="-ffile-prefix-map=$(cygpath -m "$TREE")=. \
-ffile-prefix-map=$(cygpath -m "$NSHVC")=nativeshvc -ffile-prefix-map=$W=build" "$@" > "$OUT/$to.log" 2>&1 || { tail -30 "$OUT/$to.log"; die "$to: cmake"; }
    cmake --build "$W/$to" >> "$OUT/$to.log" 2>&1 || true
    ! grep -n "error:\|undefined reference\|undefined symbol" "$OUT/$to.log" || die "$to: it was not built ($OUT/$to.log)"
    [ -f "$OUT/$to/$made" ] || die "$to: it was not built ($OUT/$to.log)"
    [ -z "$(find "$CT/src" "$CT/setup" "$OUT/data/official_recipe.c" -newer "$OUT/$to/$made" -name '*.[ch]')" ] || die "$to: the program is older than its source"
    grep -n "warning:" "$OUT/$to.log" | head || true
    PATH="$OLD" python "$NSHVC/tools/nshvc-shaders" "$(cygpath -m "$CT")/shaders" "$W/$to/shaders" "$render"
}
if want windows; then
    export PATH="$GCC:$CMAKE_DIRS:$OLD"
    program windows ct.exe d3d12 -DNSHVC_HOST=windows -DCMAKE_C_COMPILER="$(cygpath -m "$GCC")/x86_64-w64-mingw32-gcc.exe"
    export PATH="$OLD"
fi
if want linux; then
    export PATH="$LLVM:$OLD"
    program linux ct vulkan -DNSHVC_HOST=linux -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" -DNSHVC_VULKAN_INCLUDE="$VKINC"
    export PATH="$OLD"
fi

if want pack; then
    [ ! -e "$OUT/packed" ] && [ ! -e "$OUT/dist" ] || die "OUT/packed or OUT/dist is there from before: move it away first"
    mkdir -p "$OUT/dist"
    papers() {
        mkdir -p "$1/licences"
        cp "$TREE/LICENSE" "$1/licences/chronotrigger-LICENSE.txt"
        cp "$NSHVC/LICENSE" "$1/licences/nativeshvc-LICENSE.txt"
        cp "$NSHVC/NOTICE" "$1/licences/nativeshvc-NOTICE.txt"
        sed "s/@VERSION@/$VERSION/; s/@FORK@/$(git -C "$TREE" rev-parse HEAD)/; s/@ENGINE@/$(git -C "$NSHVC" rev-parse HEAD)/" "$HERE/$2" > "$1/README.txt"
    }
    D="$OUT/packed/windows/Chrono Trigger Modern Script"
    mkdir -p "$D/shaders"
    "$GCC/strip.exe" -o "$(cygpath -m "$D")/chronotrigger.exe" "$W/windows/ct.exe"
    cp "$OUT"/windows/shaders/*.dxil "$OUT"/windows/shaders/*.hlsl50 "$D/shaders/"
    papers "$D" README.windows.txt
    sed -i 's/$/\r/' "$D/README.txt"
    L="$OUT/packed/linux/ChronoTriggerModernScript"
    mkdir -p "$L/shaders"
    "$LLVM/objcopy" --strip-all "$W/linux/ct" "$(cygpath -m "$L")/chronotrigger"
    cp "$OUT"/linux/shaders/*.spv "$L/shaders/"
    cp "$OUT/linux/icon.png" "$OUT/linux/icon.argb" "$L/"
    cp "$HERE/Chrono Trigger Modern Script.sh" "$L/"
    papers "$L" README.linux.txt
    python -I "$TREE/release/check_payload.py" --data "$US" "$JP" "$DS" "$W/data/made/official.dat" --in "$W/packed/windows" "$W/packed/linux"
    python -I "$HERE/pack.py" "$W/packed" "$W/dist" "$NAME"
fi
