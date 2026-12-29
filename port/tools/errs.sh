#!/bin/sh
# usage: errs.sh File.cpp [n]   -> the first distinct errors of one source
cd "$(dirname "$0")/../src/rt" || exit 1
g++ -std=gnu++17 -fpermissive -w -fsyntax-only -m64 "$1" 2>&1 | grep -E "error" | sed -E 's/^([^:]*):([0-9]+):[0-9]+: error: /\1:\2 /' | awk '!seen[$0]++' | head -${2:-30}
