#!/bin/bash
# Compile, rebuild maps, full self-test, minigames, new menu picture.
cd "$(dirname "$0")/.."; bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1
export SETUP_QUICK=1; cmd //c "Tools\\setup.bat"; cat Tools/setup_result.txt; echo
bash Tools/test.sh | grep -vE "TESTINFO|TEST PASS"; cp Saved/ShopTest/menu.png ../Art/Preview/menu.png; cmd //c "Tools\\setup.bat"; cat Tools/setup_result.txt; echo
bash Tools/test.sh -ShopTestMini | grep -v "TESTINFO"
"/d/Fortnite/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/TattooShop.uproject")" L_Menu -game -ShopMenuShot -RenderOffscreen -ResX=1600 -ResY=900 -ForceRes -unattended -nosplash -nosound > Tools/menu.log 2>&1
bash Tools/sheet.sh s5.png 2 00_menu 08_body_00 08_body_01 08_body_10 08_body_11 06_customer 40_busy 30_laptop_00
