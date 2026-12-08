#! /usr/bin/bash

python3 py.py ../examples/2048.asm  lc-3  > ./tests/2048.asm
python3 py.py ../examples/rogue.asm lc-3 > ./tests/rogue.asm

python3 py.py ../examples/super_2048.asm  super-lc-3  > ./tests/super_2048.asm
python3 py.py ../examples/super_rogue.asm super-lc-3 > ./tests/super_rogue.asm
