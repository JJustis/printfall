#include "enemy.h"
#include "effects.h"
#include "audio.h"

#include <cmath>

static const float WALKER_SPEED = 80.0f;      // pixels per second
static const float FLYER_SPEED = 100.0f;      // pixels per second
static const float FLYER_BOB_AMPLITUDE = 20.0f;
static const float FLYER_BOB_SPEED = 2.5f;     // radians per second

static const float CENTIPEDE_SPEED = 92.0f;          // head cruise speed
static const float CENTIPEDE_BOB_AMPLITUDE = 26.0f;  // vertical sway of the head
static const float CENTIPEDE_BOB_SPEED = 2.2f;
static const float CENTIPEDE_SEGMENT_SPACING = 30.0f; // distance between section centers
static const float CENTIPEDE_SEGMENT_SIZE = 28.0f;    // collision square per section
static const float CENTIPEDE_FIRE_INTERVAL = 2.4f;
static const float CENTIPEDE_BULLET_SPEED = 330.0f;

static const int ENEMY_MAX_HEALTH = 30;
static const float HIT_FLASH_DURATION = 0.15f;

static const float TURRET_FIRE_INTERVAL = 1.8f;
static const float TURRET_BULLET_SPEED = 400.0f;

static const float CHARGER_PATROL_SPEED = 70.0f;
static const float CHARGER_RUSH_SPEED = 215.0f;   // heavy ram sprint when the player is near
static const float CHARGER_TRIGGER_RANGE = 300.0f;

static const float BOMBER_SPEED = 95.0f;
static const float BOMBER_BOB_AMPLITUDE = 14.0f;
static const float BOMBER_BOB_SPEED = 2.0f;
static const float BOMBER_DIVE_SPEED = 310.0f;
static const float BOMBER_DIVE_TIME = 0.72f;
static const float BOMBER_DIVE_INTERVAL = 2.6f;

static const float WARDEN_SPEED = 62.0f;
static const float WARDEN_BOB_AMPLITUDE = 12.0f;
static const float WARDEN_BOB_SPEED = 1.8f;
static const float WARDEN_FIRE_INTERVAL = 2.6f;
static const float WARDEN_BULLET_SPEED = 270.0f;

static const float HUMANOID_WIDTH = 22.0f;
static const float HUMANOID_HEIGHT = 40.0f;
static const float HUMANOID_FOE_SPEED = 62.0f;
static const float HUMANOID_FRIEND_SPEED = 38.0f;
static const float HUMANOID_FIRE_INTERVAL = 1.7f;
static const float HUMANOID_BULLET_SPEED = 340.0f;
static const float HUMANOID_SIGHT_RANGE = 560.0f;

static const float ENEMY_GRAVITY = 1400.0f;
static const float ENEMY_MAX_FALL_SPEED = 1000.0f;

static const int MAX_DROP_EVENTS = 16;
struct DropEvent {
    float x, y;
    bool big;
};
static DropEvent g_dropEvents[MAX_DROP_EVENTS];
static int g_dropEventCount = 0;

void enemy_system_clear_drop_events() {
    g_dropEventCount = 0;
}

static void push_drop_event(float x, float y, bool big) {
    if (g_dropEventCount >= MAX_DROP_EVENTS) return;
    g_dropEvents[g_dropEventCount].x = x;
    g_dropEvents[g_dropEventCount].y = y;
    g_dropEvents[g_dropEventCount].big = big;
    g_dropEventCount++;
}

bool enemy_system_pop_drop_event(float* outX, float* outY, bool* outBig) {
    if (g_dropEventCount <= 0) return false;
    g_dropEventCount--;
    const DropEvent& e = g_dropEvents[g_dropEventCount];
    if (outX) *outX = e.x;
    if (outY) *outY = e.y;
    if (outBig) *outBig = e.big;
    return true;
}

EnemySystem enemy_system_create() {
    EnemySystem system = {};
    for (int i = 0; i < MAX_ENEMIES; i++) {
        system.enemies[i].active = false;
    }
    enemy_system_clear_drop_events();
    return system;
}

static int lastSpawnedIndex = -1;

static Enemy* find_free_slot(EnemySystem& system) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!system.enemies[i].active) {
            lastSpawnedIndex = i;
            return &system.enemies[i];
        }
    }
    lastSpawnedIndex = -1;
    return nullptr;
}

Enemy* enemy_system_get_last_spawned(EnemySystem& system) {
    if (lastSpawnedIndex < 0 || lastSpawnedIndex >= MAX_ENEMIES) return nullptr;
    return &system.enemies[lastSpawnedIndex];
}

void enemy_system_spawn_walker(EnemySystem& system, float x, float y, float patrolMinX, float patrolMaxX,
                                int health) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Walker;
    enemy->x = x;
    enemy->y = y;
    enemy->width = 36.0f;
    enemy->height = 48.0f;
    enemy->velocityX = WALKER_SPEED;
    enemy->health = health;
    enemy->active = true;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_flyer(EnemySystem& system, float x, float y, float patrolMinX, float patrolMaxX,
                               int health) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Flyer;
    enemy->x = x;
    enemy->y = y;
    enemy->baseY = y;
    enemy->width = 32.0f;
    enemy->height = 32.0f;
    enemy->velocityX = FLYER_SPEED;
    enemy->health = health;
    enemy->active = true;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_turret(EnemySystem& system, float x, float y, int health) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Turret;
    enemy->x = x;
    enemy->y = y;
    enemy->width = 40.0f;
    enemy->height = 40.0f;
    enemy->health = health;
    enemy->active = true;
    enemy->fireTimer = TURRET_FIRE_INTERVAL;
    enemy->isBeingPrinted = true;
}


void enemy_system_spawn_charger(EnemySystem& system, float x, float y, float patrolMinX,
                                 float patrolMaxX, int health) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Charger;
    enemy->x = x;
    enemy->y = y;
    enemy->width = 44.0f;
    enemy->height = 54.0f;
    enemy->velocityX = CHARGER_PATROL_SPEED;
    enemy->health = health;
    enemy->active = true;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_bomber(EnemySystem& system, float x, float y, float patrolMinX,
                                float patrolMaxX, int health) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Bomber;
    enemy->x = x;
    enemy->y = y;
    enemy->baseY = y;
    enemy->width = 36.0f;
    enemy->height = 32.0f;
    enemy->velocityX = BOMBER_SPEED;
    enemy->health = health;
    enemy->active = true;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->fireTimer = 1.4f;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_warden(EnemySystem& system, float x, float y, float patrolMinX,
                                float patrolMaxX, int health, int shield) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Warden;
    enemy->x = x;
    enemy->y = y;
    enemy->baseY = y;
    enemy->width = 42.0f;
    enemy->height = 42.0f;
    enemy->velocityX = WARDEN_SPEED;
    enemy->health = health;
    enemy->shield = shield;
    enemy->active = true;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->fireTimer = 1.6f;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_centipede(EnemySystem& system, float x, float y, float patrolMinX,
                                   float patrolMaxX, int segmentHealth, int segments) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Centipede;
    enemy->width = 40.0f;
    enemy->height = 40.0f;
    enemy->x = x;
    enemy->y = y;
    enemy->baseY = y + enemy->height * 0.5f;
    enemy->velocityX = CENTIPEDE_SPEED;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->segmentCount = segments;
    if (enemy->segmentCount < 3) enemy->segmentCount = 3;
    if (enemy->segmentCount > MAX_CENTIPEDE_SEGMENTS) enemy->segmentCount = MAX_CENTIPEDE_SEGMENTS;
    for (int i = 0; i < enemy->segmentCount; i++) {
        enemy->segHealth[i] = (i == 0) ? segmentHealth * 2 : segmentHealth;
        enemy->segAlive[i] = true;
        enemy->segX[i] = x + enemy->width * 0.5f;
        enemy->segY[i] = enemy->baseY;
    }
    enemy->health = segmentHealth * enemy->segmentCount;
    enemy->fireTimer = 1.6f;
    enemy->hitFlashX = enemy->segX[0];
    enemy->hitFlashY = enemy->segY[0];
    enemy->segmentsReady = false;
    enemy->active = true;
    enemy->isBeingPrinted = true;
}

void enemy_system_spawn_humanoid(EnemySystem& system, float x, float y, bool friendly,
                                  float patrolMinX, float patrolMaxX, int health,
                                  bool cyborg) {
    Enemy* enemy = find_free_slot(system);
    if (!enemy) return;

    *enemy = {};
    enemy->type = EnemyType::Humanoid;
    enemy->x = x;
    enemy->y = y;
    enemy->width = HUMANOID_WIDTH;
    enemy->height = HUMANOID_HEIGHT;
    enemy->health = health;
    enemy->active = true;
    enemy->friendly = friendly;
    enemy->cyborg = cyborg;
    enemy->patrolMinX = patrolMinX;
    enemy->patrolMaxX = patrolMaxX;
    enemy->velocityX = friendly ? 0.0f : HUMANOID_FOE_SPEED;
    enemy->facingX = 1.0f;
    enemy->patrolDir = 1;
    enemy->idleTimer = 1.0f + std::fmod(std::fabs(x) * 0.37f, 1.5f); // settlers wave first
    enemy->fireTimer = HUMANOID_FIRE_INTERVAL;
    enemy->hitFlashX = x + enemy->width * 0.5f;
    enemy->hitFlashY = y + enemy->height * 0.5f;
    enemy->isBeingPrinted = false;
}

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

static void apply_gravity_and_platform_collision(Enemy& enemy, const Platform* platforms, int platformCount, float deltaTime) {
    enemy.velocityY += ENEMY_GRAVITY * deltaTime;
    if (enemy.velocityY > ENEMY_MAX_FALL_SPEED) {
        enemy.velocityY = ENEMY_MAX_FALL_SPEED;
    }

    enemy.y += enemy.velocityY * deltaTime;
    enemy.onGround = false;
    enemy.groundConveyorX = 0.0f;

    for (int i = 0; i < platformCount; i++) {
        const Platform& plat = platforms[i];
        if (!aabb_overlap(enemy.x, enemy.y, enemy.width, enemy.height,
                           plat.x, plat.y, plat.width, plat.height)) {
            continue;
        }

        if (enemy.velocityY > 0.0f) {
            enemy.y = plat.y - enemy.height;
            enemy.velocityY = 0.0f;
            enemy.onGround = true;
            if (plat.type == PlatformType::Tractor) {
                enemy.groundConveyorX = plat.tractorSpeed;
            }
        } else if (enemy.velocityY < 0.0f) {
            enemy.y = plat.y + plat.height;
            enemy.velocityY = 0.0f;
        }
    }
}

static void update_walker(Enemy& enemy, const Platform* platforms, int platformCount, float deltaTime) {
    apply_gravity_and_platform_collision(enemy, platforms, platformCount, deltaTime);

    enemy.x += (enemy.velocityX + enemy.groundConveyorX) * deltaTime;

    if (enemy.x < enemy.patrolMinX) {
        enemy.x = enemy.patrolMinX;
        enemy.velocityX = WALKER_SPEED;
    } else if (enemy.x + enemy.width > enemy.patrolMaxX) {
        enemy.x = enemy.patrolMaxX - enemy.width;
        enemy.velocityX = -WALKER_SPEED;
    }
}

static void update_flyer(Enemy& enemy, float deltaTime) {
    enemy.x += enemy.velocityX * deltaTime;

    if (enemy.x < enemy.patrolMinX) {
        enemy.x = enemy.patrolMinX;
        enemy.velocityX = FLYER_SPEED;
    } else if (enemy.x + enemy.width > enemy.patrolMaxX) {
        enemy.x = enemy.patrolMaxX - enemy.width;
        enemy.velocityX = -FLYER_SPEED;
    }

    enemy.bobTime += deltaTime;
    enemy.y = enemy.baseY + std::sin(enemy.bobTime * FLYER_BOB_SPEED) * FLYER_BOB_AMPLITUDE;
}

static void update_turret(Enemy& enemy, BulletSystem& enemyBullets, const Platform* platforms, int platformCount,
                           float deltaTime, float playerX, float playerY) {
    apply_gravity_and_platform_collision(enemy, platforms, platformCount, deltaTime);

    enemy.x += enemy.groundConveyorX * deltaTime;

    enemy.fireTimer -= deltaTime;
    if (enemy.fireTimer <= 0.0f) {
        enemy.fireTimer = TURRET_FIRE_INTERVAL;

        float originX = enemy.x + enemy.width * 0.5f;
        float originY = enemy.y + enemy.height * 0.5f;

        float dirX = playerX - originX;
        float dirY = playerY - originY;
        float length = std::sqrt(dirX * dirX + dirY * dirY);
        if (length > 0.001f) {
            dirX /= length;
            dirY /= length;
            bullet_system_spawn(enemyBullets, originX, originY, dirX * TURRET_BULLET_SPEED, dirY * TURRET_BULLET_SPEED);
        }
    }
}


static void update_humanoid(Enemy& enemy, BulletSystem& enemyBullets, const Platform* platforms,
                             int platformCount, float deltaTime, float playerX, float playerY) {
    apply_gravity_and_platform_collision(enemy, platforms, platformCount, deltaTime);
    enemy.bobTime += deltaTime;

    float minX = enemy.patrolMinX;
    float maxX = enemy.patrolMaxX - enemy.width;
    if (maxX < minX) {
        float mid = (enemy.patrolMinX + enemy.patrolMaxX) * 0.5f - enemy.width * 0.5f;
        minX = maxX = mid;
    }

    // Tractor belts drag enemies standing on them along (patrol bounds clamp).
    if (enemy.groundConveyorX != 0.0f) {
        enemy.x += enemy.groundConveyorX * deltaTime;
        if (enemy.x < minX) enemy.x = minX;
        else if (enemy.x > maxX) enemy.x = maxX;
    }

    if (enemy.friendly) {
        // Friendly settlers alternate between a short stroll and standing still
        // to wave at the player. velocityX is 0 while waving.
        enemy.idleTimer -= deltaTime;
        if (enemy.velocityX == 0.0f) {
            if (enemy.idleTimer <= 0.0f && enemy.onGround) {
                enemy.patrolDir = -enemy.patrolDir;
                enemy.velocityX = (float)enemy.patrolDir * HUMANOID_FRIEND_SPEED;
                enemy.facingX = (float)enemy.patrolDir;
                enemy.idleTimer = 0.85f + 0.15f * std::sin(enemy.bobTime * 1.7f + enemy.x * 0.05f);
            }
        } else {
            enemy.x += enemy.velocityX * deltaTime;
            if (enemy.x < minX) {
                enemy.x = minX;
                enemy.velocityX = 0.0f;
                enemy.idleTimer = 0.45f;
            } else if (enemy.x > maxX) {
                enemy.x = maxX;
                enemy.velocityX = 0.0f;
                enemy.idleTimer = 0.45f;
            } else if (enemy.idleTimer <= 0.0f) {
                enemy.velocityX = 0.0f;
                enemy.idleTimer = 2.0f + 1.0f * (0.5f + 0.5f * std::sin(enemy.bobTime * 2.3f + enemy.x * 0.05f));
            }
        }
        return;
    }

    float speed = HUMANOID_FOE_SPEED;
    if (enemy.velocityX == 0.0f) enemy.velocityX = speed;

    if (enemy.onGround) {
        enemy.x += enemy.velocityX * deltaTime;
        if (enemy.x < minX) {
            enemy.x = minX;
            enemy.velocityX = speed;
        } else if (enemy.x > maxX) {
            enemy.x = maxX;
            enemy.velocityX = -speed;
        }
        enemy.facingX = enemy.velocityX >= 0.0f ? 1.0f : -1.0f;
    }

    enemy.fireTimer -= deltaTime;
    if (enemy.fireTimer <= 0.0f && enemy.onGround) {
        enemy.fireTimer = HUMANOID_FIRE_INTERVAL;
        float originX = enemy.x + enemy.width * 0.5f;
        float originY = enemy.y + 13.0f;
        float dx = playerX - originX;
        float dy = playerY - originY;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > 0.001f && dist < HUMANOID_SIGHT_RANGE) {
            bullet_system_spawn(enemyBullets, originX, originY,
                                dx / dist * HUMANOID_BULLET_SPEED,
                                dy / dist * HUMANOID_BULLET_SPEED);
        }
    }
}

static int prev_alive_segment(const Enemy& enemy, int index) {
    for (int i = index - 1; i >= 0; i--) {
        if (enemy.segAlive[i]) return i;
    }
    return -1;
}

static void update_centipede(Enemy& enemy, BulletSystem& enemyBullets, float deltaTime,
                              float playerX, float playerY) {
    float half = enemy.width * 0.5f;
    float hx = enemy.x + half;
    float hy = enemy.y + enemy.height * 0.5f;
    float speed = std::fabs(enemy.velocityX);
    if (speed < 1.0f) speed = CENTIPEDE_SPEED;

    if (!enemy.segmentsReady) {
        float dir = enemy.velocityX >= 0.0f ? -1.0f : 1.0f;
        for (int i = 0; i < enemy.segmentCount; i++) {
            enemy.segX[i] = hx + dir * (float)i * CENTIPEDE_SEGMENT_SPACING;
            enemy.segY[i] = hy + std::sin((float)i * 0.8f) * 6.0f;
        }
        enemy.segmentsReady = true;
    }

    // Head sweeps back and forth across the shaft while bobbing vertically.
    hx += enemy.velocityX * deltaTime;
    float minX = enemy.patrolMinX + half;
    float maxX = enemy.patrolMaxX - half;
    if (maxX < minX) {
        float mid = (enemy.patrolMinX + enemy.patrolMaxX) * 0.5f;
        minX = maxX = mid;
    }
    if (hx < minX) {
        hx = minX;
        enemy.velocityX = speed;
    } else if (hx > maxX) {
        hx = maxX;
        enemy.velocityX = -speed;
    }
    enemy.bobTime += deltaTime;
    hy = enemy.baseY + std::sin(enemy.bobTime * CENTIPEDE_BOB_SPEED) * CENTIPEDE_BOB_AMPLITUDE;
    enemy.x = hx - half;
    enemy.y = hy - enemy.height * 0.5f;
    enemy.segX[0] = hx;
    enemy.segY[0] = hy;

    // Each surviving section chases the section ahead of it, weaving a little,
    // and bridges gaps where a middle section was blown off.
    for (int i = 1; i < enemy.segmentCount; i++) {
        if (!enemy.segAlive[i]) continue;
        int ahead = prev_alive_segment(enemy, i);
        if (ahead < 0) continue;
        float dx = enemy.segX[i] - enemy.segX[ahead];
        float dy = enemy.segY[i] - enemy.segY[ahead];
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 0.001f) {
            dx = enemy.velocityX >= 0.0f ? -1.0f : 1.0f;
            dy = 0.0f;
            dist = 1.0f;
        }
        float nx = dx / dist;
        float ny = dy / dist;
        float targetX = enemy.segX[ahead] + nx * CENTIPEDE_SEGMENT_SPACING;
        float targetY = enemy.segY[ahead] + ny * CENTIPEDE_SEGMENT_SPACING;
        float wave = std::sin(enemy.bobTime * 4.5f + (float)i * 0.9f) * 34.0f;
        targetX += -ny * wave * deltaTime;
        targetY += nx * wave * deltaTime;
        float follow = 1.0f - std::exp(-16.0f * deltaTime);
        enemy.segX[i] += (targetX - enemy.segX[i]) * follow;
        enemy.segY[i] += (targetY - enemy.segY[i]) * follow;
    }

    // The head periodically spits an aimed two-shot ink volley.
    enemy.fireTimer -= deltaTime;
    if (enemy.fireTimer <= 0.0f) {
        enemy.fireTimer = CENTIPEDE_FIRE_INTERVAL;
        float dirSign = enemy.velocityX >= 0.0f ? 1.0f : -1.0f;
        float originX = hx + dirSign * 18.0f;
        float originY = hy;
        float aimX = playerX - originX;
        float aimY = playerY - originY;
        float len = std::sqrt(aimX * aimX + aimY * aimY);
        if (len > 0.001f) {
            float baseAngle = std::atan2(aimY, aimX);
            for (int side = -1; side <= 1; side += 2) {
                float a = baseAngle + (float)side * 0.16f;
                bullet_system_spawn(enemyBullets, originX, originY,
                                    std::cos(a) * CENTIPEDE_BULLET_SPEED,
                                    std::sin(a) * CENTIPEDE_BULLET_SPEED);
            }
        }
    }
}

static void update_charger(Enemy& enemy, const Platform* platforms, int platformCount,
                            float deltaTime, float playerX) {
    apply_gravity_and_platform_collision(enemy, platforms, platformCount, deltaTime);

    float minX = enemy.patrolMinX;
    float maxX = enemy.patrolMaxX - enemy.width;
    if (maxX < minX) {
        float mid = (enemy.patrolMinX + enemy.patrolMaxX) * 0.5f - enemy.width * 0.5f;
        minX = maxX = mid;
    }

    float centerX = enemy.x + enemy.width * 0.5f;
    float dx = playerX - centerX;
    float speed;
    if (std::fabs(dx) < CHARGER_TRIGGER_RANGE) {
        speed = CHARGER_RUSH_SPEED;
        enemy.velocityX = (dx >= 0.0f ? 1.0f : -1.0f) * speed;
    } else {
        speed = CHARGER_PATROL_SPEED;
        if (enemy.velocityX == 0.0f) enemy.velocityX = speed;
        if (enemy.x <= minX) enemy.velocityX = speed;
        else if (enemy.x >= maxX) enemy.velocityX = -speed;
    }

    enemy.x += (enemy.velocityX + enemy.groundConveyorX) * deltaTime;
    if (enemy.x < minX) enemy.x = minX;
    else if (enemy.x > maxX) enemy.x = maxX;
}

static void update_bomber(Enemy& enemy, float deltaTime, float playerX, float playerY) {
    float half = enemy.width * 0.5f;
    float centerX = enemy.x + half;
    float centerY = enemy.y + enemy.height * 0.5f;

    if (enemy.idleTimer > 0.0f) {
        // Diving at the player: steer straight for them, then peel off.
        enemy.idleTimer -= deltaTime;
        float dx = playerX - centerX;
        float dy = playerY - centerY;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > 0.001f) {
            enemy.x += dx / len * BOMBER_DIVE_SPEED * deltaTime;
            enemy.y += dy / len * BOMBER_DIVE_SPEED * deltaTime;
            enemy.velocityX = (dx >= 0.0f ? 1.0f : -1.0f) * std::fabs(enemy.velocityX);
        }
    } else {
        enemy.x += enemy.velocityX * deltaTime;
        float minX = enemy.patrolMinX;
        float maxX = enemy.patrolMaxX - enemy.width;
        if (maxX < minX) {
            float mid = (enemy.patrolMinX + enemy.patrolMaxX) * 0.5f - half;
            minX = maxX = mid;
        }
        if (enemy.x < minX) {
            enemy.x = minX;
            enemy.velocityX = std::fabs(enemy.velocityX);
        } else if (enemy.x > maxX) {
            enemy.x = maxX;
            enemy.velocityX = -std::fabs(enemy.velocityX);
        }

        enemy.bobTime += deltaTime;
        float hoverY = enemy.baseY + std::sin(enemy.bobTime * BOMBER_BOB_SPEED) * BOMBER_BOB_AMPLITUDE;
        float follow = 1.0f - std::exp(-6.0f * deltaTime);
        enemy.y += (hoverY - enemy.y) * follow;

        enemy.fireTimer -= deltaTime;
        if (enemy.fireTimer <= 0.0f) {
            enemy.fireTimer = BOMBER_DIVE_INTERVAL;
            enemy.idleTimer = BOMBER_DIVE_TIME;
        }
    }

    if (enemy.x < enemy.patrolMinX) enemy.x = enemy.patrolMinX;
    if (enemy.x + enemy.width > enemy.patrolMaxX) enemy.x = enemy.patrolMaxX - enemy.width;
}

static void update_warden(Enemy& enemy, BulletSystem& enemyBullets, float deltaTime,
                           float playerX, float playerY) {
    enemy.x += enemy.velocityX * deltaTime;
    if (enemy.x < enemy.patrolMinX) {
        enemy.x = enemy.patrolMinX;
        enemy.velocityX = WARDEN_SPEED;
    } else if (enemy.x + enemy.width > enemy.patrolMaxX) {
        enemy.x = enemy.patrolMaxX - enemy.width;
        enemy.velocityX = -WARDEN_SPEED;
    }

    enemy.bobTime += deltaTime;
    enemy.y = enemy.baseY + std::sin(enemy.bobTime * WARDEN_BOB_SPEED) * WARDEN_BOB_AMPLITUDE;

    enemy.fireTimer -= deltaTime;
    if (enemy.fireTimer <= 0.0f) {
        enemy.fireTimer = WARDEN_FIRE_INTERVAL;
        float originX = enemy.x + enemy.width * 0.5f;
        float originY = enemy.y + enemy.height * 0.5f;
        int shots = 8;
        float baseAngle = std::atan2(playerY - originY, playerX - originX);
        for (int i = 0; i < shots; i++) {
            float a = baseAngle + (float)i * (6.2831853f / (float)shots);
            bullet_system_spawn(enemyBullets, originX, originY,
                                std::cos(a) * WARDEN_BULLET_SPEED,
                                std::sin(a) * WARDEN_BULLET_SPEED);
        }
    }
}

void enemy_system_update(EnemySystem& system, BulletSystem& enemyBullets,
                          const Platform* platforms, int platformCount,
                          float deltaTime, float playerX, float playerY) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy& enemy = system.enemies[i];
        if (!enemy.active) continue;
        if (enemy.isBeingPrinted) continue; // frozen in place while the reveal animation plays

        switch (enemy.type) {
            case EnemyType::Walker:
                update_walker(enemy, platforms, platformCount, deltaTime);
                break;
            case EnemyType::Flyer:
                update_flyer(enemy, deltaTime);
                break;
            case EnemyType::Turret:
                update_turret(enemy, enemyBullets, platforms, platformCount, deltaTime, playerX, playerY);
                break;
            case EnemyType::Centipede:
                update_centipede(enemy, enemyBullets, deltaTime, playerX, playerY);
                break;
            case EnemyType::Humanoid:
                update_humanoid(enemy, enemyBullets, platforms, platformCount, deltaTime,
                                playerX, playerY);
                break;
            case EnemyType::Charger:
                update_charger(enemy, platforms, platformCount, deltaTime, playerX);
                break;
            case EnemyType::Bomber:
                update_bomber(enemy, deltaTime, playerX, playerY);
                break;
            case EnemyType::Warden:
                update_warden(enemy, enemyBullets, deltaTime, playerX, playerY);
                break;
        }

        if (enemy.hitFlashTimer > 0.0f) {
            enemy.hitFlashTimer -= deltaTime;
        }
    }
}

static const float EXPLOSIVE_BULLET_RADIUS = 75.0f;
static const float EXPLOSIVE_SPLASH_FRACTION = 0.6f;

void enemy_system_damage(Enemy& enemy, int damage, ExplosionSystem* explosions) {
    if (!enemy.active || enemy.friendly) return;
    if (enemy.type == EnemyType::Centipede) {
        enemy_system_damage_segment(enemy, 0, damage, explosions);
        return;
    }
    enemy.hitFlashTimer = HIT_FLASH_DURATION;
    enemy.hitFlashX = enemy.x + enemy.width * 0.5f;
    enemy.hitFlashY = enemy.y + enemy.height * 0.5f;
    audio_play(Sfx::EnemyHit, 0.75f);
    if (enemy.shield > 0) {
        int absorbed = damage < enemy.shield ? damage : enemy.shield;
        enemy.shield -= absorbed;
        damage -= absorbed;
        if (enemy.shield <= 0) {
            enemy.shield = 0;
            if (explosions) {
                explosion_system_spawn(*explosions, enemy.hitFlashX, enemy.hitFlashY, 44.0f);
            }
        }
        if (damage <= 0) return;
    }
    enemy.health -= damage;
    if (enemy.health <= 0 && enemy.active) {
        enemy.active = false;
        if (enemy.type != EnemyType::Humanoid) {
            bool big = enemy.type == EnemyType::Charger || enemy.type == EnemyType::Warden;
            push_drop_event(enemy.hitFlashX, enemy.hitFlashY, big);
        }
        if (explosions) {
            float radius = enemy.width > 30.0f ? enemy.width : 30.0f;
            explosion_system_spawn(*explosions, enemy.hitFlashX, enemy.hitFlashY, radius + 8.0f);
        }
        audio_play(Sfx::Explosion, 0.65f);
    }
}

void enemy_system_damage_segment(Enemy& enemy, int index, int damage, ExplosionSystem* explosions) {
    if (!enemy.active || enemy.type != EnemyType::Centipede) return;
    if (index < 0 || index >= enemy.segmentCount || !enemy.segAlive[index]) return;

    enemy.segHealth[index] -= damage;
    audio_play(Sfx::EnemyHit, 0.7f);
    enemy.hitFlashTimer = HIT_FLASH_DURATION;
    enemy.hitFlashX = enemy.segX[index];
    enemy.hitFlashY = enemy.segY[index];
    if (enemy.segHealth[index] > 0) return;

    enemy.segAlive[index] = false;
    push_drop_event(enemy.segX[index], enemy.segY[index], index == 0);
    if (explosions) {
        explosion_system_spawn(*explosions, enemy.segX[index], enemy.segY[index], 38.0f);
    }

    if (index == 0) {
        // Head destroyed: the rest of the machine breaks apart.
        for (int i = 1; i < enemy.segmentCount; i++) {
            if (!enemy.segAlive[i]) continue;
            enemy.segAlive[i] = false;
            if (explosions) {
                explosion_system_spawn(*explosions, enemy.segX[i], enemy.segY[i], 34.0f);
            }
        }
        enemy.active = false;
        return;
    }

    bool anyAlive = false;
    for (int i = 0; i < enemy.segmentCount; i++) {
        if (enemy.segAlive[i]) { anyAlive = true; break; }
    }
    if (!anyAlive) enemy.active = false;
}

void enemy_system_area_damage(Enemy& enemy, float x, float y, float radius, int damage,
                               ExplosionSystem* explosions) {
    if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) return;
    float radiusSquared = radius * radius;

    if (enemy.type == EnemyType::Centipede) {
        if (!enemy.segmentsReady) return;
        for (int i = 0; i < enemy.segmentCount; i++) {
            if (!enemy.segAlive[i]) continue;
            float dx = enemy.segX[i] - x;
            float dy = enemy.segY[i] - y;
            if (dx * dx + dy * dy <= radiusSquared) {
                enemy_system_damage_segment(enemy, i, damage, explosions);
            }
        }
        return;
    }

    float cx = enemy.x + enemy.width * 0.5f;
    float cy = enemy.y + enemy.height * 0.5f;
    float dx = cx - x;
    float dy = cy - y;
    if (dx * dx + dy * dy <= radiusSquared) {
        enemy_system_damage(enemy, damage, explosions);
    }
}

bool enemy_system_melee_hit(Enemy& enemy, float x, float y, float width, float height,
                            int damage, ExplosionSystem* explosions) {
    if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) return false;

    if (enemy.type == EnemyType::Centipede) {
        if (!enemy.segmentsReady) return false;
        bool hitAny = false;
        float half = CENTIPEDE_SEGMENT_SIZE * 0.5f;
        for (int i = 0; i < enemy.segmentCount; i++) {
            if (!enemy.segAlive[i]) continue;
            if (aabb_overlap(x, y, width, height,
                             enemy.segX[i] - half, enemy.segY[i] - half,
                             CENTIPEDE_SEGMENT_SIZE, CENTIPEDE_SEGMENT_SIZE)) {
                enemy_system_damage_segment(enemy, i, damage, explosions);
                hitAny = true;
            }
        }
        return hitAny;
    }

    if (aabb_overlap(x, y, width, height, enemy.x, enemy.y, enemy.width, enemy.height)) {
        enemy_system_damage(enemy, damage, explosions);
        return true;
    }
    return false;
}

bool enemy_system_overlaps_box(const Enemy& enemy, float x, float y, float width, float height) {
    if (!enemy.active || enemy.friendly) return false;
    if (enemy.type == EnemyType::Centipede && enemy.segmentsReady) {
        float half = CENTIPEDE_SEGMENT_SIZE * 0.5f;
        for (int i = 0; i < enemy.segmentCount; i++) {
            if (!enemy.segAlive[i]) continue;
            if (aabb_overlap(x, y, width, height,
                             enemy.segX[i] - half, enemy.segY[i] - half,
                             CENTIPEDE_SEGMENT_SIZE, CENTIPEDE_SEGMENT_SIZE)) {
                return true;
            }
        }
        return false;
    }
    return aabb_overlap(x, y, width, height, enemy.x, enemy.y, enemy.width, enemy.height);
}

static const float STOMP_TOP_TOLERANCE = 12.0f; // feet may start this far below the top surface
static const float STOMP_MAX_DEPTH_FRACTION = 0.6f; // how far into the body counts as landing on top

static bool stomp_box(float px, float pw, float bottom, float prevBottomY,
                      float left, float top, float width, float height) {
    if (px + pw <= left + 3.0f || px >= left + width - 3.0f) return false;
    if (prevBottomY > top + STOMP_TOP_TOLERANCE) return false;
    if (bottom < top) return false;
    if (bottom > top + height * STOMP_MAX_DEPTH_FRACTION) return false;
    return true;
}

bool enemy_system_stomp(EnemySystem& system, float px, float py, float pw, float ph,
                        float prevBottomY, int damage, ExplosionSystem& explosions,
                        float* outHitX, float* outHitY) {
    float bottom = py + ph;

    for (int e = 0; e < MAX_ENEMIES; e++) {
        Enemy& enemy = system.enemies[e];
        if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) continue;

        if (enemy.type == EnemyType::Centipede) {
            if (!enemy.segmentsReady) continue;
            float half = CENTIPEDE_SEGMENT_SIZE * 0.5f;
            for (int i = 0; i < enemy.segmentCount; i++) {
                if (!enemy.segAlive[i]) continue;
                float left = enemy.segX[i] - half;
                float top = enemy.segY[i] - half;
                if (!stomp_box(px, pw, bottom, prevBottomY, left, top,
                               CENTIPEDE_SEGMENT_SIZE, CENTIPEDE_SEGMENT_SIZE)) {
                    continue;
                }
                float hitX = enemy.segX[i];
                enemy_system_damage_segment(enemy, i, damage, &explosions);
                if (outHitX) *outHitX = hitX;
                if (outHitY) *outHitY = top;
                return true;
            }
            continue;
        }

        if (!stomp_box(px, pw, bottom, prevBottomY, enemy.x, enemy.y,
                       enemy.width, enemy.height)) {
            continue;
        }
        float hitX = enemy.x + enemy.width * 0.5f;
        enemy_system_damage(enemy, damage, &explosions);
        if (outHitX) *outHitX = hitX;
        if (outHitY) *outHitY = enemy.y;
        return true;
    }
    return false;
}

void enemy_system_handle_bullet_hits(EnemySystem& system, BulletSystem& bullets,
                                      ExplosionSystem& explosions,
                                      ParticleSystem* particles) {
    float segHalf = CENTIPEDE_SEGMENT_SIZE * 0.5f;

    for (int b = 0; b < MAX_BULLETS; b++) {
        Bullet& bullet = bullets.bullets[b];
        if (!bullet.active) continue;

        for (int e = 0; e < MAX_ENEMIES && bullet.active; e++) {
            Enemy& enemy = system.enemies[e];
            if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) continue;
            if (bullet.hitMask & (1u << e)) continue;

            int hitSegment = -1;
            if (enemy.type == EnemyType::Centipede) {
                if (!enemy.segmentsReady) continue;
                for (int sIdx = 0; sIdx < enemy.segmentCount; sIdx++) {
                    if (!enemy.segAlive[sIdx]) continue;
                    if (aabb_overlap(enemy.segX[sIdx] - segHalf, enemy.segY[sIdx] - segHalf,
                                     CENTIPEDE_SEGMENT_SIZE, CENTIPEDE_SEGMENT_SIZE,
                                     bullet.x, bullet.y, 1.0f, 1.0f)) {
                        hitSegment = sIdx;
                        break;
                    }
                }
                if (hitSegment < 0) continue;
            } else if (!aabb_overlap(enemy.x, enemy.y, enemy.width, enemy.height,
                                     bullet.x, bullet.y, 1.0f, 1.0f)) {
                continue;
            }

            if (hitSegment >= 0) {
                enemy_system_damage_segment(enemy, hitSegment, bullet.damage, &explosions);
            } else {
                enemy_system_damage(enemy, bullet.damage, &explosions);
            }
            if (particles) {
                particle_burst(*particles, bullet.x, bullet.y, 6, 0.0f, 6.2831853f,
                               80.0f, 240.0f, 0.24f, 3.0f, 1.0f, 0.86f, 0.35f, 140.0f);
                particle_burst(*particles, bullet.x, bullet.y, 3, 0.0f, 6.2831853f,
                               60.0f, 180.0f, 0.16f, 3.0f, 1.0f, 1.0f, 0.9f, 0.0f);
            }

            if (bullet.upgrade == BulletUpgrade::Explosive) {
                int splashDamage = (int)((float)bullet.damage * EXPLOSIVE_SPLASH_FRACTION);
                for (int other = 0; other < MAX_ENEMIES; other++) {
                    if (other == e) continue;
                    enemy_system_area_damage(system.enemies[other], bullet.x, bullet.y,
                                             EXPLOSIVE_BULLET_RADIUS, splashDamage, &explosions);
                }
                if (enemy.type == EnemyType::Centipede) {
                    // Splash also scorches the rest of the same machine.
                    float radiusSquared = EXPLOSIVE_BULLET_RADIUS * EXPLOSIVE_BULLET_RADIUS;
                    for (int sIdx = 0; sIdx < enemy.segmentCount; sIdx++) {
                        if (sIdx == hitSegment || !enemy.segAlive[sIdx]) continue;
                        float dx = enemy.segX[sIdx] - bullet.x;
                        float dy = enemy.segY[sIdx] - bullet.y;
                        if (dx * dx + dy * dy <= radiusSquared) {
                            enemy_system_damage_segment(enemy, sIdx, splashDamage, &explosions);
                        }
                    }
                }
                explosion_system_spawn(explosions, bullet.x, bullet.y, EXPLOSIVE_BULLET_RADIUS);
                bullet.active = false;
            } else if (bullet.upgrade == BulletUpgrade::Piercing) {
                bullet.hitMask |= (1u << e);
                bullet.pierceLeft--;
                if (bullet.pierceLeft <= 0) {
                    bullet.active = false;
                }
            } else {
                bullet.active = false;
            }
        }
    }
}
