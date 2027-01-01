#include "enemy.h"
#include <cstdio>
#include <cmath>
int main(){
    EnemySystem sys = enemy_system_create();
    enemy_system_spawn_centipede(sys, 300, 200, 0, 600, 20, 7);
    Enemy& e = sys.enemies[enemy_system_get_last_spawned(sys) - &sys.enemies[0]];
    e.isBeingPrinted = false;
    BulletSystem eb = bullet_system_create();
    for (int i=0;i<10;i++) enemy_system_update(sys, eb, nullptr, 0, 0.016f, 150, 400);
    int alive=0; for(int i=0;i<e.segmentCount;i++) if(e.segAlive[i]) alive++;
    printf("segments=%d alive=%d head=(%.1f,%.1f) tail=(%.1f,%.1f) spaced_ok=%d\n", e.segmentCount, alive, e.segX[0], e.segY[0], e.segX[6], e.segY[6], e.segAlive[0]&&e.segAlive[6]);
    if (alive!=7 || !e.segmentsReady) { printf("FAIL setup\n"); return 1; }
    float d06 = std::hypot(e.segX[0]-e.segX[6], e.segY[0]-e.segY[6]);
    printf("head-tail dist=%.1f\n", d06);
    // bullet hits middle segment
    ExplosionSystem es = {};
    BulletSystem b = bullet_system_create();
    Bullet& bl = b.bullets[0]; bl.active=true; bl.damage=20; bl.upgrade=BulletUpgrade::None; bl.x=e.segX[3]; bl.y=e.segY[3]; bl.velocityX=0; bl.velocityY=0; bl.pierceLeft=0; bl.bouncesLeft=0; bl.hitMask=0;
    enemy_system_handle_bullet_hits(sys, b, es);
    printf("after bullet: seg3 alive=%d bullet active=%d active=%d\n", e.segAlive[3], bl.active, e.active);
    if (e.segAlive[3] || bl.active || !e.active) { printf("FAIL bullet\n"); return 1; }
    // chain should bridge gap
    for (int i=0;i<20;i++) enemy_system_update(sys, eb, nullptr, 0, 0.016f, 150, 400);
    printf("after gap: seg2=(%.1f,%.1f) seg4=(%.1f,%.1f)\n", e.segX[2], e.segY[2], e.segX[4], e.segY[4]);
    // melee kills tail (index 6, 20hp)
    enemy_system_melee_hit(e, e.segX[6]-20, e.segY[6]-20, 40, 40, 20, nullptr);
    printf("after melee tail alive=%d active=%d\n", e.segAlive[6], e.active);
    if (e.segAlive[6] || !e.active) { printf("FAIL melee\n"); return 1; }
    // area damage near seg 1 hits nearby segments
    enemy_system_area_damage(e, e.segX[1], e.segY[1], 40, 25, nullptr);
    printf("after area: seg0=%d seg1=%d seg2=%d active=%d\n", e.segAlive[0], e.segAlive[1], e.segAlive[2], e.active);
    EnemySystem sys2 = enemy_system_create();
    enemy_system_spawn_centipede(sys2, 300, 200, 0, 600, 20, 5);
    Enemy& e2 = sys2.enemies[enemy_system_get_last_spawned(sys2) - sys2.enemies];
    e2.isBeingPrinted=false;
    for (int i=0;i<5;i++) enemy_system_update(sys2, eb, nullptr, 0, 0.016f, 150, 400);
    // kill head with 40 dmg -> whole machine dies
    enemy_system_damage_segment(e2, 0, 40, nullptr);
    int alive2=0; for(int i=0;i<5;i++) if(e2.segAlive[i]) alive2++;
    printf("head kill: active=%d alive=%d\n", e2.active, alive2);
    if (e2.active || alive2) { printf("FAIL headkill\n"); return 1; }
    // contact box overlap
    EnemySystem sys3 = enemy_system_create();
    enemy_system_spawn_centipede(sys3, 300, 200, 0, 600, 20, 5);
    Enemy& e3 = sys3.enemies[enemy_system_get_last_spawned(sys3) - sys3.enemies];
    printf("spawn overlap head=%d far=%d\n", enemy_system_overlaps_box(e3, 300, 200, 20, 20), enemy_system_overlaps_box(e3, 0, 0, 5, 5));
    printf("ALL OK\n");
    return 0;
}
