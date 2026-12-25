#!/bin/bash
# Plays a short round with the sound system on (silent on the speakers: a window without focus is muted) and checks which song is heard where.
cd "$(dirname "$0")/.."
"/d/Fortnite/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/TattooShop.uproject")" L_Shop -game -ShopTest -ShopTestMusic $1 -RenderOffscreen -ResX=1600 -ResY=900 -ForceRes -unattended -nosplash -stdout -FullStdOutLogOutput > Tools/music.log 2>&1
echo "exit $?"; grep -oE 'TEST(INFO)? .*' Tools/music.log | sort -u; grep -aiE 'LogAudio.*(Error|Warning)|Fatal|Ensure' Tools/music.log | cut -c1-240 | sort -u | head
