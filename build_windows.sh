#!/bin/sh
set -e
mkdir -p build
CXX="${CXX:-x86_64-w64-mingw32-g++}"
$CXX -std=c++17 -O2 -Wall -Wextra -static -static-libgcc -static-libstdc++ \
    src/game/main.cpp \
    src/game/renderer.cpp \
    src/game/starfield.cpp \
    src/game/pickup.cpp \
    src/game/dropship.cpp \
    src/game/dropship_sprites.cpp \
    src/game/intro.cpp \
    src/game/player.cpp \
    src/game/sprite.cpp \
    src/game/player_sprites.cpp \
    src/game/bullet.cpp \
    src/game/bullet_sprites.cpp \
    src/game/effects.cpp \
    src/game/enemy.cpp \
    src/game/boss.cpp \
    src/game/boss_sprites.cpp \
    src/game/ending.cpp \
    src/game/upgrade_sprites.cpp \
    src/game/enemy_sprites.cpp \
    src/game/grenade.cpp \
    src/game/whip.cpp \
    src/game/tile.cpp \
    src/game/printer.cpp \
    src/game/printer_sprite.cpp \
    src/game/checkpoint.cpp \
    src/game/checkpoint_sprites.cpp \
    src/game/audio.cpp \
    src/platform/windows/platform_windows.cpp \
    -lopengl32 -lgdi32 -luser32 \
    -o build/printfall.exe
