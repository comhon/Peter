#!/bin/sh
# usage: survey.sh  -> syntax check of every runtime source, summary of the first errors per file
cd "$(dirname "$0")/../src/rt" || exit 1
for f in *.cpp; do
  n=$(g++ -std=gnu++17 -fpermissive -w -fsyntax-only -m64 "$f" 2>&1 | grep -c "error")
  echo "$n $f"
done | sort -rn
