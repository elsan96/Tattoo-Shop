#!/bin/bash
cd "$(dirname "$0")/.."; L="$LOCALAPPDATA/TattooShop/Saved"; R="$L/ShopTest"; EXE="$(ls ../Game/Windows/TattooShop/Binaries/Win64/*Shipping.exe)"; O="-RenderOffscreen -ForceRes -unattended -nosound"
rm -f "$R/result.txt" "$L"/SaveGames/*_Test.sav
timeout 60 "$EXE" -ShopMenuShot $O -ResX=1600 -ResY=900; echo "menu exit $?"
timeout 120 "$EXE" -ShopTest -ShopTestMusic ${O/-nosound/} -ResX=960 -ResY=540; echo "music exit $?"; grep -v TESTINFO "$R/result.txt"; rm -f "$R/result.txt" "$L"/SaveGames/*_Test.sav
S=$(date +%s); timeout 520 "$EXE" -ShopTest -ShopPersian $O -ResX=1600 -ResY=900; echo "single exit $? after $(( $(date +%s)-S )) s"; grep -vE "TESTINFO|PASS" "$R/result.txt"; mv "$R/result.txt" "$R/single.txt"; rm -f "$L"/SaveGames/*_Test.sav
timeout 200 "$EXE" -ShopNetTest $O -ResX=960 -ResY=540 & H=$!; sleep 25; timeout 170 "$EXE" -ShopNetTest -ShopJoin $O -ResX=960 -ResY=540; echo "friend exit $?"; wait $H; echo "host exit $?"; cat "$R/result.txt"; ls "$L/SaveGames" 2>/dev/null
