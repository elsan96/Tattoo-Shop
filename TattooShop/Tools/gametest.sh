#!/bin/bash
cd "$(dirname "$0")/.."; L="$LOCALAPPDATA/TattooShop/Saved"; R="$L/ShopTest"; EXE="$(ls ../Game/Windows/TattooShop/Binaries/Win64/*Shipping.exe)"; O="-RenderOffscreen -ForceRes -unattended -nosound"
rm -f "$R/result.txt" "$L"/SaveGames/*_Test.sav
timeout 60 "$EXE" -ShopMenuShot $O -ResX=1600 -ResY=900; echo "menu exit $?"
timeout 120 "$EXE" -ShopTest -ShopTestMusic ${O/-nosound/} -ResX=960 -ResY=540; echo "music exit $?"; grep -v TESTINFO "$R/result.txt"; rm -f "$R/result.txt" "$L"/SaveGames/*_Test.sav
S=$(date +%s); timeout 520 "$EXE" -ShopTest -ShopPersian $O -ResX=1600 -ResY=900; echo "single exit $? after $(( $(date +%s)-S )) s"; grep -vE "TESTINFO|PASS" "$R/result.txt"; mv "$R/result.txt" "$R/single.txt"; rm -f "$L"/SaveGames/*_Test.sav
timeout 200 "$EXE" -ShopNetTest $O -ResX=960 -ResY=540 & H=$!; sleep 25; timeout 170 "$EXE" -ShopNetTest -ShopJoin $O -ResX=960 -ResY=540; echo "friend exit $?"; wait $H; echo "host exit $?"; cat "$R/result.txt"; ls "$L/SaveGames" 2>/dev/null
# two players again, through Epic with a room code
if [ -f ../Game/Windows/TattooShop/Content/Data/online.txt ]; then
	rm -f "$R/result.txt" "$R/code.txt" "$L"/SaveGames/*_Test.sav
	timeout 460 "$EXE" -ShopNetTest -ShopOnline $O -ResX=960 -ResY=540 & H=$!; for i in $(seq 90); do [ -f "$R/code.txt" ] && break; sleep 1; done
	timeout 300 "$EXE" -ShopNetTest -ShopJoin -ShopOnlineFresh $O -ResX=960 -ResY=540; echo "online friend exit $?"; wait $H; echo "online host exit $?"; grep -E "FAIL|DONE" "$R/result.txt"; rm -f "$L"/SaveGames/*_Test.sav
fi
