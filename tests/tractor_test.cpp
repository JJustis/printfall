#include "player.h"
#include "enemy.h"
#include "bullet.h"
#include <cstdio>
#include <cmath>

static InputState empty_input() {
    InputState in = {};
    return in;
}

int main() {
    // --- Tractor belt carries an idle standing player to the right. ---
    Platform plats[2] = {};
    plats[0].x = 100; plats[0].y = 400; plats[0].width = 400; plats[0].height = 24;
    plats[0].type = PlatformType::Tractor; plats[0].tractorSpeed = 120.0f;
    Player p = player_create(150, 400 - 32);
    InputState in = empty_input();
    for (int i = 0; i < 60; i++) player_update(p, in, plats, 1, 1.0f / 60.0f, 720.0f);
    float moved = p.x - 150.0f;
    printf("tractor idle drift after 1s: %.1f px (expect ~120)\n", moved);
    if (moved < 100.0f || moved > 140.0f) return 1;

    // Walking against the belt should still work but slower than open ground.
    p = player_create(300, 400 - 32);
    in = empty_input(); in.moveLeft = true;
    float startX = p.x;
    for (int i = 0; i < 60; i++) player_update(p, in, plats, 1, 1.0f / 60.0f, 720.0f);
    float net = p.x - startX;
    printf("walking left on 120 belt: %.1f px/s net (expect ~-180)\n", net);
    if (net > -150.0f || net < -210.0f) return 1;

    // Belt drags an enemy walker along, clamped by patrol bounds.
    Platform ep[1] = {};
    ep[0].x = 0; ep[0].y = 400; ep[0].width = 720; ep[0].height = 24;
    ep[0].type = PlatformType::Tractor; ep[0].tractorSpeed = 60.0f;
    EnemySystem es = enemy_system_create();
    enemy_system_spawn_walker(es, 300, 400 - 48, 0, 720, 30);
    Enemy* w = enemy_system_get_last_spawned(es);
    w->isBeingPrinted = false;
    BulletSystem eb = bullet_system_create();
    float ex0 = w->x;
    for (int i = 0; i < 60; i++) enemy_system_update(es, eb, ep, 1, 1.0f / 60.0f, 0, 0);
    printf("walker on 60 belt: dx=%.1f (expect +60 +/- bounce)\n", w->x - ex0);

    // Enemy on a plain platform is unaffected by belt logic.
    Platform np[1] = {};
    np[0].x = 0; np[0].y = 400; np[0].width = 720; np[0].height = 24;
    EnemySystem es2 = enemy_system_create();
    enemy_system_spawn_walker(es2, 300, 400 - 48, 0, 720, 30);
    Enemy* w2 = enemy_system_get_last_spawned(es2);
    w2->isBeingPrinted = false;
    bool ok = true;
    for (int i = 0; i < 5; i++) enemy_system_update(es2, eb, np, 1, 1.0f / 60.0f, 0, 0);
    if (std::fabs(w2->groundConveyorX) > 0.001f) ok = false;
    printf("plain platform conveyor: %.1f (expect 0)\n", w2->groundConveyorX);
    if (!ok) return 1;

    // --- Ice: sliding decays far slower than on normal ground. ---
    Platform ice[1] = {};
    ice[0].x = 0; ice[0].y = 400; ice[0].width = 720; ice[0].height = 24;
    ice[0].type = PlatformType::Ice;
    Player pi = player_create(100, 400 - 32);
    for (int i = 0; i < 30; i++) player_update(pi, in /* moveLeft still true? */, ice, 1, 1.0f / 60.0f, 720.0f);
    // reset input, give the player a shove by walking right for 0.5s then let go
    pi = player_create(100, 400 - 32);
    InputState inR = empty_input(); inR.moveRight = true;
    for (int i = 0; i < 30; i++) player_update(pi, inR, ice, 1, 1.0f / 60.0f, 720.0f);
    float vAtRelease = pi.velocityX;
    float xAtRelease = pi.x;
    for (int i = 0; i < 30; i++) player_update(pi, empty_input(), ice, 1, 1.0f / 60.0f, 720.0f);
    float iceSlideDist = pi.x - xAtRelease;
    float iceVAfter = pi.velocityX;
    printf("ice: v release=%.0f, after 0.5s v=%.0f, slide dist=%.1f\n", vAtRelease, iceVAfter, iceSlideDist);
    if (iceVAfter < vAtRelease * 0.5f) return 1;   // should still be sliding
    if (!pi.groundIsIce) return 1;

    // Same on normal ground: stops within 0.5s.
    Platform norm[1] = {};
    norm[0].x = 0; norm[0].y = 400; norm[0].width = 720; norm[0].height = 24;
    Player pn = player_create(100, 400 - 32);
    for (int i = 0; i < 30; i++) player_update(pn, inR, norm, 1, 1.0f / 60.0f, 720.0f);
    float nRel = pn.velocityX;
    for (int i = 0; i < 30; i++) player_update(pn, empty_input(), norm, 1, 1.0f / 60.0f, 720.0f);
    printf("normal: v release=%.0f, after 0.5s v=%.0f\n", nRel, pn.velocityX);
    if (std::fabs(pn.velocityX) > 0.5f) return 1;
    if (pn.groundIsIce) return 1;

    printf("TRACTOR + ICE OK\n");
    return 0;
}
