#include "pickup.h"
#include "enemy.h"
#include "sprite.h"
#include <cstdio>
#include <cmath>

void renderer_draw_rect(float,float,float,float,float,float,float,float){}
void renderer_draw_circle(float,float,float,float,float,float,float){}
void renderer_draw_triangle(float,float,float,float,float,float,float,float,float,float){}
SpriteTexture sprite_upload(const SpriteFrame&){ SpriteTexture t={0,1,1}; return t; }
void renderer_draw_line(float,float,float,float,float,float,float,float,float){}
void sprite_draw(const SpriteTexture&, float, float, float, bool){}

int main() {
    PickupSystem ps = pickup_system_create();
    Platform plat = {};
    plat.x = 100; plat.y = 400; plat.width = 200; plat.height = 30;
    // spawn pops up, falls, lands on platform top
    pickup_system_spawn(ps, PickupType::TempSpread, 150, 380);
    float t = 0;
    for (int i = 0; i < 240; i++) { pickup_system_update(ps, &plat, 1, 1.0f/60.0f); t += 1.0f/60.0f; }
    if (!ps.pickups[0].active) { printf("FAIL vanished early\n"); return 1; }
    if (!ps.pickups[0].onGround) { printf("FAIL not landed\n"); return 1; }
    if (std::fabs((ps.pickups[0].y + ps.pickups[0].height) - 400.0f) > 0.01f) { printf("FAIL land y=%.2f\n", ps.pickups[0].y); return 1; }
    // collect miss then hit
    PickupType got = PickupType::Count;
    if (pickup_system_collect(ps, 400, 400, 28, 32, &got)) { printf("FAIL collected far\n"); return 1; }
    if (!pickup_system_collect(ps, 130, 370, 28, 32, &got) || got != PickupType::TempSpread) { printf("FAIL collect\n"); return 1; }
    if (ps.pickups[0].active) { printf("FAIL still active\n"); return 1; }
    // expire
    pickup_system_spawn(ps, PickupType::InkBomb, 150, 380);
    for (int i = 0; i < (int)(PICKUP_LIFETIME * 60.0f) + 5; i++) pickup_system_update(ps, &plat, 1, 1.0f/60.0f);
    if (ps.pickups[0].active) { printf("FAIL no expire\n"); return 1; }
    // bullet upgrade mapping
    if (pickup_bullet_upgrade(PickupType::TempPiercing) != BulletUpgrade::Piercing) { printf("FAIL map\n"); return 1; }
    if (pickup_bullet_upgrade(PickupType::InkBomb) != BulletUpgrade::None) { printf("FAIL map bomb\n"); return 1; }

    // Enemy drop events
    EnemySystem es = enemy_system_create();
    ExplosionSystem ex = {};
    BulletSystem b = {}, eb = {};
    enemy_system_spawn_walker(es, 100, 200, 0, 300, 10);
    Enemy* w = enemy_system_get_last_spawned(es);
    w->isBeingPrinted = false;
    enemy_system_damage(*w, 50, &ex);
    float dx, dy; bool big;
    if (!enemy_system_pop_drop_event(&dx, &dy, &big)) { printf("FAIL no drop event\n"); return 1; }
    if (big) { printf("FAIL walker big\n"); return 1; }
    if (enemy_system_pop_drop_event(&dx, &dy, &big)) { printf("FAIL extra event\n"); return 1; }
    // centipede: segment kill from non-head -> small, head kill -> big
    enemy_system_spawn_centipede(es, 400, 120, 300, 600, 10, 4);
    Enemy* c = enemy_system_get_last_spawned(es);
    c->isBeingPrinted = false;
    enemy_system_update(es, b, nullptr, 0, 0.016f, 500, 300);
    enemy_system_damage_segment(*c, 1, 50, &ex);
    if (!enemy_system_pop_drop_event(&dx, &dy, &big) || big) { printf("FAIL seg drop\n"); return 1; }
    enemy_system_damage_segment(*c, 0, 500, &ex);
    if (!enemy_system_pop_drop_event(&dx, &dy, &big) || !big) { printf("FAIL head drop\n"); return 1; }
    // clear
    enemy_system_spawn_walker(es, 100, 200, 0, 300, 10);
    enemy_system_damage(*enemy_system_get_last_spawned(es), 50, &ex);
    enemy_system_clear_drop_events();
    if (enemy_system_pop_drop_event(&dx, &dy, &big)) { printf("FAIL clear\n"); return 1; }
    // Floating mega chip: hovers in place, ignores platforms, collectible by jump
    pickup_system_clear(ps);
    pickup_system_spawn_floating(ps, PickupType::SpaceChip, 250, 150);
    for (int i = 0; i < 120; i++) pickup_system_update(ps, &plat, 1, 1.0f/60.0f);
    if (!ps.pickups[0].active || !ps.pickups[0].floating) { printf("FAIL chip not floating\n"); return 1; }
    if (ps.pickups[0].onGround || std::fabs(ps.pickups[0].y + ps.pickups[0].height * 0.5f - 150.0f) > 0.01f) {
        printf("FAIL chip drifted y=%.2f\n", ps.pickups[0].y); return 1;
    }
    if (pickup_name(PickupType::SpaceChip)[0] == 0) { printf("FAIL chip name\n"); return 1; }
    if (pickup_bullet_upgrade(PickupType::SpaceChip) != BulletUpgrade::None) { printf("FAIL chip upgrade\n"); return 1; }
    got = PickupType::Count;
    if (!pickup_system_collect(ps, 240, 140, 28, 32, &got) || got != PickupType::SpaceChip) {
        printf("FAIL chip collect\n"); return 1;
    }
    printf("PICKUP OK\n");
    return 0;
}
