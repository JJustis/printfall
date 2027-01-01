#include "enemy.h"
#include <cstdio>
int main() {
    EnemySystem sys = enemy_system_create();
    ExplosionSystem ex = {};
    // Walker: x=100,y=200,w=36,h=48 -> top=200, bottom of player at 204 (just inside)
    enemy_system_spawn_walker(sys, 100, 200, 0, 300, 30);
    Enemy* w = enemy_system_get_last_spawned(sys);
    w->isBeingPrinted = false;
    float hx = 0, hy = 0;
    // Hitting from the side (player bottom well below 60% of body) -> no stomp
    if (enemy_system_stomp(sys, 90, 230, 28, 32, 255, 20, ex, &hx, &hy)) { printf("FAIL side\n"); return 1; }
    // Rising through from below (prevBottom below top+tol) -> no stomp
    if (enemy_system_stomp(sys, 104, 168, 28, 32, 230, 20, ex, &hx, &hy)) { printf("FAIL below\n"); return 1; }
    // Standing on ground with feet just touching top: prevBottom = 190 (above), bottom=204 -> stomp
    if (!enemy_system_stomp(sys, 104, 172, 28, 32, 190, 20, ex, &hx, &hy)) { printf("FAIL top\n"); return 1; }
    if (w->health != 10 || hx != 118 || hy != 200) { printf("FAIL dmg health=%d hx=%.1f hy=%.1f\n", w->health, hx, hy); return 1; }
    // horizontal miss
    if (enemy_system_stomp(sys, 300, 172, 28, 32, 190, 20, ex, &hx, &hy)) { printf("FAIL xmiss\n"); return 1; }
    // Kill
    if (!enemy_system_stomp(sys, 104, 172, 28, 32, 190, 20, ex, &hx, &hy)) { printf("FAIL kill stomp\n"); return 1; }
    if (w->active || ex.explosions.empty()) { printf("FAIL kill active=%d ex=%zu\n", w->active, ex.explosions.size()); return 1; }
    // Printed enemy is not stompable
    EnemySystem s2 = enemy_system_create();
    enemy_system_spawn_turret(s2, 100, 200, 40);
    if (enemy_system_stomp(s2, 104, 176, 28, 32, 190, 20, ex, &hx, &hy)) { printf("FAIL printed\n"); return 1; }

    // Centipede: stomp only the landed-on segment
    EnemySystem s3 = enemy_system_create();
    enemy_system_spawn_centipede(s3, 200, 200, 100, 500, 20, 4);
    Enemy* c = enemy_system_get_last_spawned(s3);
    c->isBeingPrinted = false;
    c->segmentsReady = true;
    c->segmentCount = 4;
    for (int i = 0; i < 4; i++) { c->segX[i] = 200 - i * 30.0f; c->segY[i] = 200; c->segHealth[i] = 20; c->segAlive[i] = true; }
    // Segment 2 center at x=140, top=186; player feet at bottom=190, prev=182, px=126..154
    if (!enemy_system_stomp(s3, 126, 158, 28, 32, 182, 20, ex, &hx, &hy)) { printf("FAIL cent\n"); return 1; }
    if (c->segAlive[2] || !c->segAlive[0] || !c->segAlive[1] || !c->segAlive[3]) { printf("FAIL cent seg\n"); return 1; }
    if (c->segHealth[0] != 20 || c->segHealth[1] != 20 || c->segHealth[3] != 20) { printf("FAIL cent others\n"); return 1; }
    printf("STOMP TESTS OK\n");
    return 0;
}
