#!/bin/sh
# Builds AppRecipes.TextureGuard.asi and its test. The 32-bit clang of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.TextureGuard.asi texture_guard.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--image-base=0x400000,--no-dynamicbase -o test_texture_guard.exe test_texture_guard.c
