#!/bin/bash
# Full self-test in English (also reads every text on screen), then the English menu picture.
cd "$(dirname "$0")/.."; bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1
bash Tools/test.sh -ShopEnglish | grep -vE "TESTINFO|TEST PASS: (a|the|every|six|and|it)"; cp Saved/ShopTest/menu_en.png ../Art/Preview/menu_en.png && SETUP_QUICK=1 cmd //c "Tools\\setup.bat"; cat Tools/setup_result.txt; echo; ls -la Content/UI
bash Tools/sheet.sh s6.png 2 01_creator 08_minigame 30_laptop_00 30_laptop_01 30_laptop_02 30_laptop_04 30_laptop_06 30_laptop_07 21_front_named 30_laptop_03
