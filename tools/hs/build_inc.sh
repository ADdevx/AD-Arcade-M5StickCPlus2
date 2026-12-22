#!/bin/bash
# Banc complet (harness3) incremental : seuls les .cpp modifies sont recompiles ; tout si un .h commun change.
cd "$(dirname "$0")"; mkdir -p obj_full
newh=$(ls -t ../../src/common.h ../../src/px16.h inc/*.h | head -1)
for f in $(ls ../../src/*.cpp | grep -v -F -e main.cpp -e .ino.cpp); do
  n=$(basename "$f" .cpp); o=obj_full/$n.o; r=""
  for d in "$f" "$newh" $(grep -oE '"[a-z0-9_]+_art\.h"' "$f" | tr -d '"' | sed 's#^#../../src/#'); do [ "$d" -nt "$o" ] && r=1; done
  if [ ! -f "$o" ] || [ -n "$r" ]; then echo "$f $o"; fi
done | xargs -r -P 4 -n 2 sh -c 'python -m ziglang c++ -std=c++17 -O1 -w -DZTEST -Iinc -c "$0" -o "$1"' 2>&1 | grep -E "error|note" | head -40
python -m ziglang c++ -std=c++17 -O1 -w -DZTEST -Iinc -o "${1:-sim_inc.exe}" harness3.cpp obj_full/*.o 2>&1 | head -40
