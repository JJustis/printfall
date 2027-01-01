#include "dropship.h"
#include "enemy.h"
#include "sprite.h"
#include <cstdio>
#include <cmath>

void renderer_draw_rect(float,float,float,float,float,float,float,float){}
void renderer_draw_circle(float,float,float,float,float,float,float){}
void renderer_draw_triangle(float,float,float,float,float,float,float,float,float,float){}
void renderer_draw_line(float,float,float,float,float,float,float,float,float){}
void sprite_draw(const SpriteTexture&, float, float, float, bool){}
SpriteTexture dropship_sprite_create(bool){ SpriteTexture t={0,1,1}; return t; }
SpriteTexture sprite_upload(const SpriteFrame&){ SpriteTexture t={0,1,1}; return t; }

int main() {
    ExplosionSystem ex = {};
    BulletSystem eb = {};
    Platform plat = {};
    plat.x = 100; plat.y = 400; plat.width = 200; plat.height = 24; plat.type = PlatformType::Normal;

    // --- humanoid behaviour
    EnemySystem es = enemy_system_create();
    enemy_system_spawn_humanoid(es, 150, 200, true, 100, 300);
    Enemy* fr = enemy_system_get_last_spawned(es);
    if (!fr || fr->type != EnemyType::Humanoid || !fr->friendly || fr->isBeingPrinted) { printf("FAIL spawn friend\n"); return 1; }
    if (enemy_system_overlaps_box(*fr, 150, 200, 22, 40)) { printf("FAIL friend overlap\n"); return 1; }
    enemy_system_damage(*fr, 999, &ex);
    if (!fr->active) { printf("FAIL friend hurt\n"); return 1; }
    float hx, hy, dx, dy; bool big;
    if (enemy_system_stomp(es, 150, 130, 22, 40, 160, 20, ex, &hx, &hy)) { printf("FAIL stomp friend\n"); return 1; }
    for (int i = 0; i < 200; i++) enemy_system_update(es, eb, &plat, 1, 1.0f/60.0f, 150, 380);
    if (!fr->onGround || std::fabs((fr->y + fr->height) - 400.0f) > 0.01f) { printf("FAIL friend land y=%.1f\n", fr->y); return 1; }
    if (fr->x < 100.0f - 0.01f || fr->x + fr->width > 300.0f + 0.01f) { printf("FAIL friend patrol x=%.1f\n", fr->x); return 1; }
    int friendlyBullets = 0;
    for (int i = 0; i < MAX_BULLETS; i++) if (eb.bullets[i].active) friendlyBullets++;
    if (friendlyBullets != 0) { printf("FAIL friend fired\n"); return 1; }

    // foe trooper: lands, fires aimed bullets, can be killed, no drop event
    enemy_system_spawn_humanoid(es, 150, 200, false, 100, 300, 40);
    Enemy* fo = enemy_system_get_last_spawned(es);
    for (int i = 0; i < 200; i++) enemy_system_update(es, eb, &plat, 1, 1.0f/60.0f, 150, 380);
    if (!fo->onGround) { printf("FAIL foe land\n"); return 1; }
    for (int i = 0; i < MAX_BULLETS; i++) if (eb.bullets[i].active) { friendlyBullets++; eb.bullets[i].active = false; }
    if (friendlyBullets == 0) { printf("FAIL foe did not fire\n"); return 1; }
    if (!enemy_system_overlaps_box(*fo, fo->x, fo->y, 22, 40)) { printf("FAIL foe overlap\n"); return 1; }
    enemy_system_damage(*fo, 40, &ex);
    if (fo->active) { printf("FAIL foe not killed\n"); return 1; }
    if (enemy_system_pop_drop_event(&dx, &dy, &big)) { printf("FAIL humanoid dropped pickup event\n"); return 1; }

    // --- dropship cycle
    EnemySystem es2 = enemy_system_create();
    Platform plats[2];
    plats[0] = plat;                                   // at y=400, player center y=540 -> gap 124
    plats[1] = {100, 4050, 200, 24, PlatformType::Normal};
    DropshipSystem ships = dropship_system_create(1234u);
    ships.spawnTimer = 0.0f;
    ships.spawnIntervalMin = 1.0f; ships.spawnIntervalMax = 1.0f;
    float cameraY = 150.0f, viewH = 699.0f;
    dropship_system_update(ships, es2, plats, 2, 1.0f/60.0f, 360, 540, cameraY, viewH);
    int activeShips = 0;
    for (int i = 0; i < MAX_DROPSHIPS; i++) if (ships.ships[i].active) activeShips++;
    if (activeShips == 0) { printf("FAIL no ship dispatched\n"); return 1; }

    bool sawHover = false, sawLeave = false, delivered = false;
    for (int step = 0; step < 60 * 12; step++) {
        dropship_system_update(ships, es2, plats, 2, 1.0f/60.0f, 360, 540, cameraY, viewH);
        enemy_system_update(es2, eb, plats, 2, 1.0f/60.0f, 360, 540);
        int humans = 0;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (es2.enemies[i].active && es2.enemies[i].type == EnemyType::Humanoid) humans++;
        }
        if (humans > 0) delivered = true;
        for (int i = 0; i < MAX_DROPSHIPS; i++) {
            if (!ships.ships[i].active) continue;
            if (ships.ships[i].state == DropshipState::Hovering) sawHover = true;
            if (ships.ships[i].state == DropshipState::Leaving && ships.ships[i].delivered) sawLeave = true;
        }
    }
    if (!sawHover || !delivered || !sawLeave) { printf("FAIL cycle hover=%d delivered=%d leave=%d\n", sawHover, delivered, sawLeave); return 1; }
    // humanoid should have landed on the platform (y top around 360)
    int found = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy& e = es2.enemies[i];
        if (!e.active || e.type != EnemyType::Humanoid) continue;
        found++;
        if (std::fabs((e.y + e.height) - 400.0f) > 0.05f) { printf("FAIL humanoid not on platform y=%.1f bottom=%.1f\n", e.y, e.y+e.height); return 1; }
        if (e.x < 104.0f - 0.01f || e.x + e.width > 296.0f + 0.01f) { printf("FAIL humanoid bounds x=%.1f\n", e.x); return 1; }
        printf("humanoid landed friendly=%d at x=%.1f y=%.1f\n", (int)e.friendly, e.x, e.y);
    }
    if (found == 0) { printf("FAIL no humans\n"); return 1; }

    // no suitable platform -> no dispatch
    DropshipSystem ships2 = dropship_system_create(99u);
    ships2.spawnTimer = 0.0f;
    EnemySystem es3 = enemy_system_create();
    Platform farPlat = {100, 4050, 200, 24, PlatformType::Normal};
    for (int step = 0; step < 60 * 3; step++) dropship_system_update(ships2, es3, &farPlat, 1, 1.0f/60.0f, 360, 540, cameraY, viewH);
    for (int i = 0; i < MAX_DROPSHIPS; i++) if (ships2.ships[i].active) { printf("FAIL dispatched without platform\n"); return 1; }

    printf("DROPSHIP OK\n");
    return 0;
}
