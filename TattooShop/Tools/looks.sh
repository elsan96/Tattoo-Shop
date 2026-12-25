#!/bin/bash
# Import what is new and photograph every outfit and hairstyle in the game: Saved/ShopTest/outfits.png, hair.png
cd "$(dirname "$0")/.."
if [ "$1" != shots ]; then bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1; SETUP_QUICK=1 cmd //c "Tools\\setup.bat"; cat Tools/setup_result.txt; echo; grep -a "LogPython: Error" Tools/setup.log | cut -c1-220 | head -8; fi
bash Tools/test.sh -ShopTestLooks | head -12; cd Saved/ShopTest; B="/d/Blender Foundation/Blender 5.3/blender.exe"; G="$(cygpath -m "$TEMP/mh/grid.py")"
MSYS_NO_PATHCONV=1 "$B" -b --factory-startup -P "$G" -- outfits.png 14 160 640 2 look_0_0?.png look_0_1[0-3].png look_1_0?.png look_1_1[0-3].png >/dev/null 2>&1
MSYS_NO_PATHCONV=1 "$B" -b --factory-startup -P "$G" -- hair.png 10 60 760 2 look_0_1[4-9].png look_0_2?.png look_0_3?.png look_1_1[4-9].png look_1_2?.png look_1_3?.png >/dev/null 2>&1; ls -la outfits.png hair.png
MSYS_NO_PATHCONV=1 "$B" -b --factory-startup -P "$G" -- cars.png 4 0 1600 2 car_*.png >/dev/null 2>&1; ls -la cars.png
