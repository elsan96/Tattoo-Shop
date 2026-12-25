#!/bin/bash
# Two copies of the game: one hosts, one joins. Prints the checks of both.
cd "$(dirname "$0")/.."; S=$(date +%s); UE="/d/Fortnite/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"; P="$(cygpath -w "$PWD/TattooShop.uproject")"; O="-game -ShopNetTest -RenderOffscreen -ResX=960 -ResY=540 -ForceRes -unattended -nosplash -nosound -stdout -FullStdOutLogOutput"
rm -f Saved/SaveGames/*_Test.sav
"$UE" "$P" "L_Shop?listen" $O > Tools/net_host.log 2>&1 & H=$!
for i in $(seq 60); do grep -aq "Bringing up level for play took" Tools/net_host.log && break; sleep 1; done; sleep 4
"$UE" "$P" 127.0.0.1 $O -log=net_friend.log > Tools/net_friend.log 2>&1; wait $H
echo "after $(( $(date +%s)-S )) s"; grep -ahoE 'TEST .*' Tools/net_host.log Tools/net_friend.log | awk '!x[$0]++'; grep -ahE 'Error:|Ensure|Fatal|ConnectionLost|NetworkFailure' Tools/net_host.log Tools/net_friend.log | sed 's/^\[[^]]*\]\[[ 0-9]*\]//' | cut -c1-240 | sort | uniq -c | sort -rn | head -15
