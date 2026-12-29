#include "grenade.h"
#include "player.h" // for the Platform struct
#include "enemy.h"  // for EnemySystem

static const float GRENADE_GRAVITY = 1400.0f;
static const float GRENADE_FUSE_TIME = 1.5f;
static const float STICKY_FUSE_TIME = 2.0f;
static const float GRENADE_EXPLOSION_RADIUS = 90.0f;
static const float GRENADE_BOUNCE_DAMPING = 0.5f;

GrenadeSystem grenade_system_create() {
    GrenadeSystem system = {};
    for (int i = 0; i < MAX_GRENADES; i++) {
        system.grenades[i].active = false;
    }
    return system;
}

void grenade_system_throw(GrenadeSystem& system, float x, float y, float velocityX, float velocityY, bool sticky) {
    for (int i = 0; i < MAX_GRENADES; i++) {
        if (system.grenades[i].active) continue;

        Grenade& grenade = system.grenades[i];
        grenade.x = x;
        grenade.y = y;
        grenade.velocityX = velocityX;
        grenade.velocityY = velocityY;
        grenade.fuseTimer = sticky ? STICKY_FUSE_TIME : GRENADE_FUSE_TIME;
        grenade.active = true;
        grenade.exploded = false;
        grenade.explosionRadius = GRENADE_EXPLOSION_RADIUS;
        grenade.sticky = sticky;
        grenade.stuck = false;
        return;
    }
}

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

void grenade_system_update(GrenadeSystem& system, const Platform* platforms, int platformCount,
                            EnemySystem& enemies, float deltaTime) {
    for (int i = 0; i < MAX_GRENADES; i++) {
        Grenade& grenade = system.grenades[i];
        grenade.exploded = false;
        if (!grenade.active) continue;

        if (!grenade.stuck) {
            grenade.velocityY += GRENADE_GRAVITY * deltaTime;
            grenade.x += grenade.velocityX * deltaTime;
            grenade.y += grenade.velocityY * deltaTime;

            // Sticky bombs attach to the first enemy they touch.
            if (grenade.sticky) {
                for (int e = 0; e < MAX_ENEMIES; e++) {
                    Enemy& enemy = enemies.enemies[e];
                    if (!enemy.active || enemy.isBeingPrinted) continue;
                    if (enemy_system_overlaps_box(enemy, grenade.x - 4.0f, grenade.y - 4.0f, 8.0f, 8.0f)) {
                        grenade.stuck = true;
                        grenade.velocityX = 0.0f;
                        grenade.velocityY = 0.0f;
                        break;
                    }
                }
            }

            // Check platforms: sticky bombs stop dead and attach; normal
            // grenades bounce off with damping.
            for (int p = 0; p < platformCount && !grenade.stuck; p++) {
                const Platform& plat = platforms[p];
                if (!plat.isSolid()) continue;
                if (aabb_overlap(grenade.x - 4.0f, grenade.y - 4.0f, 8.0f, 8.0f,
                                  plat.x, plat.y, plat.width, plat.height)) {
                    if (grenade.velocityY > 0.0f) {
                        grenade.y = plat.y - 4.0f;
                        if (grenade.sticky) {
                            grenade.stuck = true;
                            grenade.velocityX = 0.0f;
                            grenade.velocityY = 0.0f;
                        } else {
                            grenade.velocityY = -grenade.velocityY * GRENADE_BOUNCE_DAMPING;
                            grenade.velocityX *= GRENADE_BOUNCE_DAMPING;
                        }
                    }
                }
            }
        }

        grenade.fuseTimer -= deltaTime;
        if (grenade.fuseTimer <= 0.0f) {
            grenade.active = false;
            grenade.exploded = true;
        }
    }
}
