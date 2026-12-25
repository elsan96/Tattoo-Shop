#!/bin/bash
# Builds both wardrobes at the same time.
export BLENDER_USER_RESOURCES="$(cygpath -m /tmp/mh/user)"
for g in F M; do MSYS_NO_PATHCONV=1 "/d/Blender Foundation/Blender 5.3/blender.exe" -b --python "$(cygpath -m "$PWD/../..")/Art/Blender/build_wardrobe.py" -- $g 2>&1 | grep -E "^(HAIR|OUTFIT|SPLIT|TUCK|DONE)|Error|error|line " | grep -v "mpfb.init" | cut -c1-260 & done; wait
