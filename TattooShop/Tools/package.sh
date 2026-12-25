#!/bin/bash
# Compiles, packages, then plays the finished game: one player through the menu, then two players.
cd "$(dirname "$0")/.."; bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1
# the keys for online play go into the game, not to GitHub
[ $(grep -cE "=[^[:space:]]{8,}" ../Online/epic.txt 2>/dev/null || echo 0) -ge 5 ] && grep -E "=[^[:space:]]" ../Online/epic.txt > Content/Data/online.txt && echo "online play: keys found" || echo "online play: no keys yet"
S=$(date +%s); cmd //c "Tools\\package.bat"; X=$?; echo "package exit $X after $(( $(date +%s)-S )) s"; [ $X = 0 ] || { grep -aE "error|Error:" Tools/package.log | cut -c1-260 | head -20; exit 1; }
cp ../Art/Assets/CREDITS.txt ../Game/Windows/CREDITS.txt; bash Tools/gametest.sh
