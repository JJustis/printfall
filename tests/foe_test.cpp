#include "enemy.h"
#include "bullet.h"
#include "effects.h"
#include "player.h"
#include <cstdio>
#include <cmath>
int main(){
    EnemySystem sys = enemy_system_create();
    BulletSystem eb = bullet_system_create();
    ExplosionSystem ex = {};
    Platform plats[1] = {};
    plats[0].x=0; plats[0].y=200; plats[0].width=800; plats[0].height=24; plats[0].type=PlatformType::Normal;
    enemy_system_spawn_charger(sys, 100, 100, 20, 400, 80);
    Enemy* ch = enemy_system_get_last_spawned(sys);
    if(!ch) return 1;
    ch->isBeingPrinted=false;
    enemy_system_spawn_bomber(sys, 200, 60, 20, 500, 40);
    Enemy* bo = enemy_system_get_last_spawned(sys);
    bo->isBeingPrinted=false;
    enemy_system_spawn_warden(sys, 300, 80, 20, 600, 45, 30);
    Enemy* wa = enemy_system_get_last_spawned(sys);
    wa->isBeingPrinted=false;
    // charger should rush toward player when close
    for(int i=0;i<30;i++) enemy_system_update(sys, eb, plats, 1, 1.0f/60.0f, ch->x + 40.0f, 150);
    if(!(ch->x > 120.0f)) { printf("charger did not rush: %f\n", ch->x); return 1; }
    // warden damage: shield absorbs first
    enemy_system_damage(*wa, 20, &ex);
    if(wa->shield != 10 || wa->health != 45) { printf("warden shield bad: s=%d h=%d\n", wa->shield, wa->health); return 1; }
    enemy_system_damage(*wa, 25, &ex);
    if(wa->shield != 0 || wa->health != 30) { printf("warden shield break bad: s=%d h=%d\n", wa->shield, wa->health); return 1; }
    enemy_system_damage(*wa, 40, &ex);
    if(wa->active) { printf("warden should die\n"); return 1; }
    // bomber dive: after cooldown it should move toward player strongly
    float y0 = bo->y;
    float maxY = y0;
    for(int i=0;i<180;i++) { enemy_system_update(sys, eb, plats, 1, 1.0f/60.0f, bo->x, y0 + 300.0f); if (bo->y > maxY) maxY = bo->y; }
    if(!(maxY > y0 + 100.0f)) { printf("bomber did not dive: y0=%f maxY=%f\n", y0, maxY); return 1; }
    if(!(bo->y < y0 + 40.0f)) { printf("bomber did not return to hover: y0=%f y=%f\n", y0, bo->y); return 1; }
    printf("NEW FOES OK\n");
    return 0;
}
