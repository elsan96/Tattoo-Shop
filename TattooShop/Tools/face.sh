#!/bin/bash
cd "$(dirname "$0")/.."; bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1
export SETUP_QUICK=1; cmd //c "Tools\\setup.bat"; cat Tools/setup_result.txt; grep -a "LogPython: Error" Tools/setup.log | cut -c1-200 | head -5
bash Tools/test.sh "-ShopTestMini -ShopTestFace" | grep "TEST DONE"; cd Saved/ShopTest
MSYS_NO_PATHCONV=1 "/d/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -P "$(cygpath -m "$TEMP/mh/crop.py")" -- faces.png 08_body_01.png 08_body_11.png 08_body_00.png >/dev/null 2>&1; ls -la faces.png
