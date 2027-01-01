#include <cmath>
#include <algorithm>
#include "boss.h"
#include <cstdio>
int main() {
    for (int t = 0; t < BOSS_COUNT; t++) {
        Boss b = boss_create((BossType)t, 1);
        boss_begin_fight(b);
        bool sawExposed = false, sawHidden = false;
        int exposedFrames = 0;
        float px = 360, py = 500; // player
        float maxShotDist = 0;
        for (int i = 0; i < 60 * 40; i++) {
            float dt = 1.0f / 60.0f;
            boss_update(b, dt, 200.0f, 720.0f, px, py, 360.0f);
            if (b.weakPointExposed) { sawExposed = true; exposedFrames++; } else sawHidden = true;
            for (int s = 0; s < MAX_BOSS_SHOTS; s++) if (b.shots[s].active)
                maxShotDist = std::max(maxShotDist, std::fabs(b.shots[s].y - 200.0f));
            if (sawExposed && i % 90 == 0) {
                int dealt = boss_damage(b, 1000);
                if (dealt > 0 && b.health > 0) {
                    // must respect cap
                    if (dealt > (int)b.phaseDamageCap) { printf("CAP FAIL type %d\n", t); return 1; }
                }
            }
        }
        printf("type %d (%s): exposed=%d hidden=%d exposedFrames=%d health=%d/%d maxShotDist=%.0f\n",
               t, boss_name((BossType)t), sawExposed, sawHidden, exposedFrames, b.health, b.maxHealth, maxShotDist);
        if (!sawExposed || !sawHidden) { printf("STATE FAIL\n"); return 1; }
    }
    // kill flow
    for (int t = 0; t < BOSS_COUNT; t++) {
        Boss b = boss_create((BossType)t, 3);
        boss_begin_fight(b);
        b.health = 1; b.weakPointExposed = true; b.phaseDamageDealt = 0; b.phaseDamageCap = 50;
        int d = boss_damage(b, 10);
        if (b.health != 0 || d != 1) { printf("KILL FAIL\n"); return 1; }
    }
    printf("BOSS TESTS OK\n");
    return 0;
}
