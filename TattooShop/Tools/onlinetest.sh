#!/bin/bash
# Two copies of the game meet through Epic: the host opens a room, the friend types its code. Needs the keys in ../Online/epic.txt.
cd "$(dirname "$0")/.."; S=$(date +%s); UE="/d/Fortnite/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"; P="$(cygpath -w "$PWD/TattooShop.uproject")"; O="-game -ShopNetTest -RenderOffscreen -ResX=960 -ResY=540 -ForceRes -unattended -nosplash -nosound -stdout -FullStdOutLogOutput"; C=Saved/ShopTest/code.txt
rm -f Saved/SaveGames/*_Test.sav
[ -f "$C" ] && mv -f "$C" "$C.old"
"$UE" "$P" "L_Shop?listen?bUseIPSockets" $O -ShopOnline > Tools/online_host.log 2>&1 & H=$!
for i in $(seq 280); do [ -f "$C" ] && break; kill -0 $H 2>/dev/null || break; sleep 1; done
if [ -f "$C" ]; then echo "room open after $(( $(date +%s)-S )) s"; "$UE" "$P" L_Menu $O -ShopJoin -ShopOnlineFresh > Tools/online_friend.log 2>&1; else echo "no room"; : > Tools/online_friend.log; fi
wait $H; echo "after $(( $(date +%s)-S )) s"; grep -ahoE 'TEST .*' Tools/online_host.log Tools/online_friend.log | awk '!x[$0]++'
grep -ahE 'Epic: |Error:|Ensure|Fatal|ConnectionLost|NetworkFailure|EOSNetDriver' Tools/online_host.log Tools/online_friend.log | sed 's/^\[[^]]*\]\[[ 0-9]*\]//' | cut -c1-220 | sort | uniq -c | sort -rn | head -20
