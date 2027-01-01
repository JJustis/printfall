#include "player.h"
#include <cstdio>
#include <cmath>

static InputState empty_input() { InputState in = {}; return in; }

int main() {
    Platform bal[1] = {};
    bal[0].x = 100; bal[0].y = 400; bal[0].width = 280; bal[0].height = 24;
    bal[0].type = PlatformType::Balance;
    InputState in = empty_input();

    // Standing near the centre: plank stays level, player stays put.
    Player pc = player_create(100 + 140 - 14, 400 - 32);
    for (int i = 0; i < 60; i++) player_update(pc, in, bal, 1, 1.0f / 60.0f, 720.0f);
    printf("centered: tilt=%.3f x=%.1f (expect ~0 tilt, x=226)\n", bal[0].tilt, pc.x);
    if (std::fabs(bal[0].tilt) > 0.01f) return 1;
    if (std::fabs(pc.x - 226.0f) > 0.5f) return 1;

    // Standing on the right side: tilts right and slides the player off the edge.
    Player pr = player_create(100 + 220 - 14, 400 - 32);
    float tiltMid = 0.0f;
    bool slid = false;
    float x0 = pr.x;
    for (int i = 0; i < 240; i++) {
        player_update(pr, in, bal, 1, 1.0f / 60.0f, 720.0f);
        if (i == 20) tiltMid = bal[0].tilt;
        if (pr.x > x0 + 20.0f) slid = true;
        if (pr.x > 100 + 280 - 14) break;
    }
    printf("right side: tilt@0.33s=%.3f slid=%d final x=%.1f (platform ends 380)\n", tiltMid, (int)slid, pr.x);
    if (tiltMid < 0.3f) return 1;
    if (!slid) return 1;

    // Left side tilts the other way.
    Platform bal2[1] = { bal[0] };
    bal2[0].tilt = 0.0f;
    Player pl = player_create(100 + 40 - 14, 400 - 32);
    for (int i = 0; i < 60; i++) player_update(pl, in, bal2, 1, 1.0f / 60.0f, 720.0f);
    printf("left side: tilt=%.3f (expect negative), x=%.1f\n", bal2[0].tilt, pl.x);
    if (bal2[0].tilt > -0.3f) return 1;

    // Unloaded planks settle back to level.
    for (int i = 0; i < 90; i++) player_update(pl, in, bal2, 1, 1.0f / 60.0f, 720.0f);
    printf("unloaded: tilt=%.3f (expect 0)\n", bal2[0].tilt);
    if (std::fabs(bal2[0].tilt) > 0.001f) return 1;

    // Walking against the tip still gets you across (player speed beats slide).
    Platform bal3[1] = { bal[0] };
    bal3[0].tilt = 0.0f;
    Player px = player_create(100 + 20 - 14, 400 - 32);
    InputState inR = empty_input(); inR.moveRight = true;
    for (int i = 0; i < 45; i++) player_update(px, inR, bal3, 1, 1.0f / 60.0f, 720.0f);
    printf("walking right from left end: x=%.1f tilt=%.3f (expect x>150)\n", px.x, bal3[0].tilt);
    if (px.x < 150.0f) return 1;

    printf("BALANCE OK\n");
    return 0;
}
