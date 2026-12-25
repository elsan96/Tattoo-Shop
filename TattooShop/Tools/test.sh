#!/bin/bash
# Lets the game play itself off screen; prints the checks. Pictures: Saved/ShopTest
cd "$(dirname "$0")/.."; S=$(date +%s)
"/d/Fortnite/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/TattooShop.uproject")" L_Shop -game -ShopTest $1 -RenderOffscreen -ResX=1600 -ResY=900 -ForceRes -unattended -nosplash -nosound -stdout -FullStdOutLogOutput > Tools/test.log 2>&1
echo "exit $? after $(( $(date +%s)-S )) s"; grep -oE 'TEST(INFO)? .*' Tools/test.log | sort -u; grep -E 'Error:|Ensure|Assertion|Fatal' Tools/test.log | sed 's/^\[[^]]*\]\[[ 0-9]*\]//' | cut -c1-240 | sort | uniq -c | sort -rn | head -20
