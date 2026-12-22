#!/bin/bash
# Banc v1.10.5 (Invaders / Meteors / Stack) : harness_look.cpp inclut lui-meme ces trois jeux.
# Objets gardes dans obj_fix/ : seuls les .cpp modifies sont recompiles (tout, si un .h change).
cd "$(dirname "$0")"; mkdir -p obj_fix
CXX="python -m ziglang c++ -std=c++17 -O1 -w -DZTEST -Iinc"
newh=$(ls -t ../../src/*.h inc/*.h | head -1)
for f in $(ls ../../src/*.cpp | grep -v -F -e main.cpp -e .ino.cpp -e invaders.cpp -e space.cpp -e stack.cpp -e breakout.cpp -e ski.cpp -e maze.cpp); do
  o=obj_fix/$(basename "$f" .cpp).o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$newh" -nt "$o" ]; then echo "$f $o"; fi
done | xargs -r -P 4 -n 2 sh -c 'python -m ziglang c++ -std=c++17 -O1 -w -DZTEST -Iinc -c "$0" -o "$1"'
$CXX -o "${1:-sim_look.exe}" harness_look.cpp $(ls obj_fix/*.o | grep -v -e breakout -e /ski.o -e maze) 2>&1 | head -40
