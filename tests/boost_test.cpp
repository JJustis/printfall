#include "player.h"
#include <cstdio>
#include <cmath>

static InputState empty_input() { InputState in = {}; return in; }

int main() {
    Platform boost[1] = {};
    boost[0].x = 0; boost[0].y = 400; boost[0].width = 720; boost[0].height = 24;
    boost[0].type = PlatformType::Boost;
    Player p = player_create(100, 400 - 32);
    InputState in = empty_input(); in.moveRight = true;
    float maxV = 0.0f;
    for (int i = 0; i < 40; i++) {
        player_update(p, in, boost, 1, 1.0f / 60.0f, 720.0f);
        if (p.velocityX > maxV) maxV = p.velocityX;
    }
    printf("boost run speed: %.1f (expect ~%.0f, normal max 300)\n", maxV, 300.0f * BOOST_SPEED_MULT);
    if (maxV < 460.0f) return 1;
    if (std::fabs(p.groundSpeedMult - BOOST_SPEED_MULT) > 0.001f) return 1;

    // Leaving the pad: multiplier resets, speed sheds smoothly instead of snapping.
    Platform normal[1] = {};
    normal[0].x = 0; normal[0].y = 400; normal[0].width = 720; normal[0].height = 24;
    p.x = 100; p.velocityX = 300.0f * BOOST_SPEED_MULT; p.y = 400 - 32;
    player_update(p, in, normal, 1, 1.0f / 60.0f, 720.0f);
    printf("after 1 frame off pad: mult=%.2f v=%.1f (expect mult 1.0, v<495)\n", p.groundSpeedMult, p.velocityX);
    if (std::fabs(p.groundSpeedMult - 1.0f) > 0.001f) return 1;
    if (p.velocityX < 440.0f || p.velocityX > 495.5f) return 1;
    for (int i = 0; i < 20; i++) player_update(p, in, normal, 1, 1.0f / 60.0f, 720.0f);
    printf("after 0.35s off pad: v=%.1f (expect 300)\n", p.velocityX);
    if (std::fabs(p.velocityX - 300.0f) > 1.0f) return 1;

    // Normal platform baseline still caps at 300.
    Player pn = player_create(100, 400 - 32);
    float nMax = 0.0f;
    for (int i = 0; i < 40; i++) { player_update(pn, in, normal, 1, 1.0f / 60.0f, 720.0f); if (pn.velocityX > nMax) nMax = pn.velocityX; }
    printf("normal run speed: %.1f (expect 300)\n", nMax);
    if (nMax > 300.5f) return 1;

    printf("BOOST OK\n");
    return 0;
}
