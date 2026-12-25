#!/bin/bash
# Compiles and prints only what matters.
cd "$(dirname "$0")/.."; cmd //c "Tools\\build.bat"; echo "exit $?"; grep -iE 'error|Result:|warning C|LNK' Tools/build.log | sort -u | sed 's/.*Source.TattooShop.//' | cut -c1-320 | head -60
