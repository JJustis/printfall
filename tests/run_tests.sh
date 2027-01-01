#!/bin/sh
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
G="$ROOT/src/game"
OUT="${TMPDIR:-/tmp}/printfall_tests"
mkdir -p "$OUT"
CXX="${CXX:-g++}"
FLAGS="-std=c++17 -O1 -I$G"
LIBS="-lX11 -lGL"
FAIL=0

build_and_run() {
    name="$1"; src="$2"; shift 2
    if $CXX $FLAGS "$ROOT/tests/$src" "$@" $LIBS -o "$OUT/$name" 2>"$OUT/$name.build.log"; then
        if "$OUT/$name"; then :; else echo "FAIL: $name"; FAIL=1; fi
    else
        echo "BUILD FAIL: $name"
        cat "$OUT/$name.build.log"
        FAIL=1
    fi
}

build_and_run boss boss_test.cpp "$G/boss.cpp" "$G/boss_sprites.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/renderer.cpp" "$G/sprite.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run tractor tractor_test.cpp "$G/player.cpp" "$G/enemy.cpp" "$G/enemy_sprites.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/sprite.cpp" "$G/renderer.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run dropship dropship_test.cpp "$G/dropship.cpp" "$G/enemy.cpp" "$G/enemy_sprites.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run boost boost_test.cpp "$G/player.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run balance balance_test.cpp "$G/player.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run foe foe_test.cpp "$G/enemy.cpp" "$G/player.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/sprite.cpp" "$G/renderer.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run pickup pickup_test.cpp "$G/pickup.cpp" "$G/enemy.cpp" "$G/enemy_sprites.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/upgrade_sprites.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run stomp stomp_test.cpp "$G/enemy.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/sprite.cpp" "$G/renderer.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread
build_and_run cent cent_test.cpp "$G/enemy.cpp" "$G/bullet.cpp" "$G/effects.cpp" "$G/sprite.cpp" "$G/renderer.cpp" "$G/audio.cpp" -lpulse-simple -lpulse -pthread

if [ "$FAIL" -ne 0 ]; then
    echo "SOME TESTS FAILED"
    exit 1
fi
echo "ALL TESTS OK"
