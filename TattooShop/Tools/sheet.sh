#!/bin/bash
# sheet.sh out.png cols a b c ... : combines test pictures (names without .png)
cd "$(dirname "$0")/../Saved/ShopTest"; O=$1; C=$2; shift 2; F=(); for n in "$@"; do F+=("$n.png"); done
MSYS_NO_PATHCONV=1 "/d/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -P "$(cygpath -m "$TEMP/mh/sheet.py")" -- "$O" "$C" "${F[@]}" >/dev/null 2>&1
