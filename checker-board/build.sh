#! /bin/bash
cc -o exe -Wall -g -DNDEBUG src/checker-board.c src/pointer.c src/surface.c src/shm.c src/xdg/xdg-shell-protocol.c src/stb/stb.c -lwayland-client -lrt -lm
