#!/bin/bash
# Compiles, packages, then plays the finished game: one player through the menu, then two players.
cd "$(dirname "$0")/.."; bash Tools/build.sh | tee "$TEMP/mh/b.txt"; grep -q Succeeded "$TEMP/mh/b.txt" || exit 1
S=$(date +%s); cmd //c "Tools\\package.bat"; X=$?; echo "package exit $X after $(( $(date +%s)-S )) s"; [ $X = 0 ] || { grep -aE "error|Error:" Tools/package.log | cut -c1-260 | head -20; exit 1; }
cp ../Art/Assets/CREDITS.txt ../Game/Windows/CREDITS.txt; bash Tools/gametest.sh
