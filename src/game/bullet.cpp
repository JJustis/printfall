#include "bullet.h"
#include "player.h" // for Platform

#include <cmath>

static const float BULLET_LIFETIME = 1.2f; // seconds
static const float PIERCING_LIFETIME = 1.4f;
static const float BOUNCING_LIFETIME = 2.2f;
static const float BOUNCING_RADIUS = 4.0f;

static const int PIERCING_PASSES = 3;
static const int BOUNCING_BOUNCES = 3;

BulletSystem bullet_system_create() {
    BulletSystem system = {};
    for (int i = 0; i < MAX_BULLETS; i++) {
        system.bullets[i].active = false;
    }
    return system;
}

void bullet_system_spawn(BulletSystem& system, float x, float y, float velocityX, float velocityY,
                          BulletUpgrade upgrade, int damage) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (system.bullets[i].active) continue;

        Bullet& bullet = system.bullets[i];
        bullet.x = x;
        bullet.y = y;
        bullet.velocityX = velocityX;
        bullet.velocityY = velocityY;
        bullet.lifetime = BULLET_LIFETIME;
        bullet.active = true;
        bullet.upgrade = upgrade;
        bullet.damage = damage;
        bullet.pierceLeft = (upgrade == BulletUpgrade::Piercing) ? PIERCING_PASSES : 0;
        bullet.bouncesLeft = (upgrade == BulletUpgrade::Bouncing) ? BOUNCING_BOUNCES : 0;
        bullet.fxTimer = 0.0f;
        bullet.hitMask = 0;

        if (upgrade == BulletUpgrade::Piercing) bullet.lifetime = PIERCING_LIFETIME;
        if (upgrade == BulletUpgrade::Bouncing) bullet.lifetime = BOUNCING_LIFETIME;
        return;
    }
    // No free slot: oldest bullets simply keep going, new shot is dropped.
}

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

void bullet_system_update(BulletSystem& system, const Platform* platforms, int platformCount,
                          float deltaTime) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet& bullet = system.bullets[i];
        if (!bullet.active) continue;

        float oldX = bullet.x;
        float oldY = bullet.y;

        bullet.x += bullet.velocityX * deltaTime;
        bullet.y += bullet.velocityY * deltaTime;
        bullet.lifetime -= deltaTime;
        if (bullet.fxTimer > 0.0f) {
            bullet.fxTimer -= deltaTime;
            if (bullet.fxTimer < 0.0f) bullet.fxTimer = 0.0f;
        }

        if (bullet.lifetime <= 0.0f) {
            bullet.active = false;
            continue;
        }

        if (bullet.upgrade != BulletUpgrade::Bouncing || platforms == nullptr) continue;

        for (int p = 0; p < platformCount && bullet.active; p++) {
            const Platform& plat = platforms[p];
            if (!plat.isSolid()) continue;

            if (!aabb_overlap(bullet.x - BOUNCING_RADIUS, bullet.y - BOUNCING_RADIUS,
                              BOUNCING_RADIUS * 2.0f, BOUNCING_RADIUS * 2.0f,
                              plat.x, plat.y, plat.width, plat.height)) {
                continue;
            }

            // Decide which axis to reflect on by checking which side the
            // bullet came from on the previous step.
            bool wasAbove = oldY + BOUNCING_RADIUS <= plat.y;
            bool wasBelow = oldY - BOUNCING_RADIUS >= plat.y + plat.height;
            bool wasLeft = oldX + BOUNCING_RADIUS <= plat.x;
            bool wasRight = oldX - BOUNCING_RADIUS >= plat.x + plat.width;

            if (wasAbove || wasBelow) {
                bullet.y = wasAbove ? plat.y - BOUNCING_RADIUS : plat.y + plat.height + BOUNCING_RADIUS;
                bullet.velocityY = -bullet.velocityY;
            } else if (wasLeft || wasRight) {
                bullet.x = wasLeft ? plat.x - BOUNCING_RADIUS : plat.x + plat.width + BOUNCING_RADIUS;
                bullet.velocityX = -bullet.velocityX;
            } else {
                // Fallback: reflect the smaller velocity component.
                if (std::fabs(bullet.velocityX) > std::fabs(bullet.velocityY)) {
                    bullet.velocityX = -bullet.velocityX;
                } else {
                    bullet.velocityY = -bullet.velocityY;
                }
            }

            bullet.fxTimer = 0.14f;
            bullet.bouncesLeft--;
            if (bullet.bouncesLeft <= 0) {
                bullet.active = false;
            }
        }
    }
}
