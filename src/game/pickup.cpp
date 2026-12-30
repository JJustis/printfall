#include "pickup.h"

#include <cmath>

#include "renderer.h"

static const float PICKUP_GRAVITY = 1300.0f;
static const float PICKUP_POP_SPEED = 260.0f;
static const float PICKUP_MAX_FALL_SPEED = 700.0f;
static const float PICKUP_MAGNET_MARGIN = 6.0f;

PickupSystem pickup_system_create() {
    PickupSystem system = {};
    for (int i = 0; i < PICKUP_MAX; i++) {
        system.pickups[i].active = false;
    }
    return system;
}

void pickup_system_clear(PickupSystem& system) {
    for (int i = 0; i < PICKUP_MAX; i++) {
        system.pickups[i].active = false;
    }
}

void pickup_system_spawn(PickupSystem& system, PickupType type, float centerX, float centerY) {
    Pickup* slot = nullptr;
    for (int i = 0; i < PICKUP_MAX; i++) {
        if (!system.pickups[i].active) {
            slot = &system.pickups[i];
            break;
        }
    }
    if (!slot) {
        // Recycle the oldest drop so a busy fight never loses the newest one.
        float oldestAge = -1.0f;
        for (int i = 0; i < PICKUP_MAX; i++) {
            if (system.pickups[i].age > oldestAge) {
                oldestAge = system.pickups[i].age;
                slot = &system.pickups[i];
            }
        }
    }
    if (!slot) return;

    *slot = {};
    slot->active = true;
    slot->type = type;
    slot->width = PICKUP_SIZE;
    slot->height = PICKUP_SIZE;
    slot->x = centerX - PICKUP_SIZE * 0.5f;
    slot->y = centerY - PICKUP_SIZE * 0.5f;
    slot->velocityY = -PICKUP_POP_SPEED;
    slot->onGround = false;
    slot->age = 0.0f;
    slot->bobPhase = (float)((int)(centerX * 7.0f + centerY * 3.0f) % 628) * 0.01f;
}

void pickup_system_update(PickupSystem& system, const Platform* platforms, int platformCount,
                           float deltaTime) {
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup& p = system.pickups[i];
        if (!p.active) continue;

        p.age += deltaTime;
        p.bobPhase += deltaTime;
        if (p.age >= PICKUP_LIFETIME) {
            p.active = false;
            continue;
        }

        if (p.onGround) continue;

        p.velocityY += PICKUP_GRAVITY * deltaTime;
        if (p.velocityY > PICKUP_MAX_FALL_SPEED) p.velocityY = PICKUP_MAX_FALL_SPEED;

        float prevBottom = p.y + p.height;
        p.y += p.velocityY * deltaTime;
        float bottom = p.y + p.height;

        if (p.velocityY > 0.0f) {
            for (int pi = 0; pi < platformCount; pi++) {
                const Platform& plat = platforms[pi];
                if (plat.broken) continue;
                if (p.x + p.width <= plat.x || p.x >= plat.x + plat.width) continue;
                if (prevBottom <= plat.y + 1.0f && bottom >= plat.y) {
                    p.y = plat.y - p.height;
                    p.velocityY = 0.0f;
                    p.onGround = true;
                    break;
                }
            }
        }
    }
}

bool pickup_system_collect(PickupSystem& system, float px, float py, float pw, float ph,
                            PickupType* outType) {
    float mx = px - PICKUP_MAGNET_MARGIN;
    float my = py - PICKUP_MAGNET_MARGIN;
    float mw = pw + PICKUP_MAGNET_MARGIN * 2.0f;
    float mh = ph + PICKUP_MAGNET_MARGIN * 2.0f;

    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup& p = system.pickups[i];
        if (!p.active) continue;
        if (mx < p.x + p.width && mx + mw > p.x && my < p.y + p.height && my + mh > p.y) {
            p.active = false;
            if (outType) *outType = p.type;
            return true;
        }
    }
    return false;
}

BulletUpgrade pickup_bullet_upgrade(PickupType type) {
    switch (type) {
        case PickupType::TempSpread:    return BulletUpgrade::Spread;
        case PickupType::TempPiercing:  return BulletUpgrade::Piercing;
        case PickupType::TempBouncing:  return BulletUpgrade::Bouncing;
        case PickupType::TempExplosive: return BulletUpgrade::Explosive;
        default: return BulletUpgrade::None;
    }
}

const char* pickup_name(PickupType type) {
    switch (type) {
        case PickupType::TempSpread:    return "TEMP SPREAD";
        case PickupType::TempPiercing:  return "TEMP PIERCING";
        case PickupType::TempBouncing:  return "TEMP BOUNCING";
        case PickupType::TempExplosive: return "TEMP EXPLOSIVE";
        case PickupType::InkBomb:       return "INK BOMB";
        case PickupType::AegisShield:   return "AEGIS SHIELD";
        default: return "";
    }
}

static void pickup_colors(PickupType type, float* r, float* g, float* b) {
    switch (type) {
        case PickupType::TempSpread:    *r = 0.55f; *g = 0.85f; *b = 1.0f;  break;
        case PickupType::TempPiercing:  *r = 0.40f; *g = 1.0f;  *b = 0.90f; break;
        case PickupType::TempBouncing:  *r = 0.50f; *g = 1.0f;  *b = 0.55f; break;
        case PickupType::TempExplosive: *r = 1.0f;  *g = 0.62f; *b = 0.22f; break;
        case PickupType::InkBomb:       *r = 1.0f;  *g = 0.38f; *b = 0.62f; break;
        case PickupType::AegisShield:   *r = 0.45f; *g = 0.80f; *b = 1.0f;  break;
        default: *r = 1.0f; *g = 1.0f; *b = 1.0f; break;
    }
}

void pickup_draw(const PickupSystem& system, float elapsedTime,
                 const SpriteTexture* upgradeIcons) {
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup& p = system.pickups[i];
        if (!p.active) continue;

        // Flicker during the final seconds before a drop vanishes.
        if (p.age > PICKUP_LIFETIME - PICKUP_BLINK_TIME) {
            float blink = std::fmod(p.age * 9.0f, 1.0f);
            if (blink < 0.45f) continue;
        }

        float r, g, b;
        pickup_colors(p.type, &r, &g, &b);

        float bob = p.onGround ? std::sin(p.bobPhase * 3.2f) * 2.5f : 0.0f;
        float cx = p.x + p.width * 0.5f;
        float cy = p.y + p.height * 0.5f + bob;
        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 5.0f + p.bobPhase);

        // Glow halo + capsule body.
        renderer_draw_circle(cx, cy, 20.0f + pulse * 3.5f, r, g, b, 0.14f);
        renderer_draw_circle(cx, cy, 14.0f, r, g, b, 0.42f);
        renderer_draw_circle(cx, cy, 12.0f, 0.05f, 0.06f, 0.11f, 0.94f);
        renderer_draw_circle(cx, cy, 9.0f, 0.11f, 0.13f, 0.22f, 0.85f);

        // Orbiting energy motes.
        for (int k = 0; k < 4; k++) {
            float ang = elapsedTime * 2.4f + (float)k * 1.5707963f + p.bobPhase;
            float ox = cx + std::cos(ang) * 17.0f;
            float oy = cy + std::sin(ang) * 17.0f;
            renderer_draw_rect(ox - 1.5f, oy - 1.5f, 3.0f, 3.0f, r, g, b, 0.9f);
        }

        BulletUpgrade bu = pickup_bullet_upgrade(p.type);
        if (bu != BulletUpgrade::None && upgradeIcons) {
            int iconIndex = (int)bu - (int)BulletUpgrade::Spread;
            if (iconIndex < 0) iconIndex = 0;
            if (iconIndex > 3) iconIndex = 3;
            const SpriteTexture& icon = upgradeIcons[iconIndex];
            float scale = 1.5f; // 16px art -> 24px
            float ix = cx - (float)icon.width * scale * 0.5f;
            float iy = cy - (float)icon.height * scale * 0.5f;
            sprite_draw(icon, ix, iy, scale, false);
        } else if (p.type == PickupType::InkBomb) {
            // Ink bomb: dark spherical casing, fuse and burning spark.
            renderer_draw_circle(cx, cy + 1.5f, 8.5f, 0.10f, 0.09f, 0.15f, 1.0f);
            renderer_draw_circle(cx, cy + 1.5f, 8.5f, 0.55f, 0.20f, 0.42f, 0.55f);
            renderer_draw_circle(cx - 3.0f, cy - 1.5f, 2.6f, 1.0f, 0.62f, 0.85f, 0.9f);
            renderer_draw_rect(cx - 2.5f, cy - 9.0f, 5.0f, 3.5f, 0.42f, 0.38f, 0.52f, 1.0f);
            renderer_draw_line(cx + 1.0f, cy - 8.5f, cx + 5.5f, cy - 12.5f, 2.0f,
                               0.75f, 0.68f, 0.55f, 1.0f);
            float spark = 2.0f + 1.0f * pulse;
            renderer_draw_circle(cx + 6.0f, cy - 13.0f, spark + 1.8f, 1.0f, 0.55f, 0.15f, 0.55f);
            renderer_draw_circle(cx + 6.0f, cy - 13.0f, spark, 1.0f, 0.9f, 0.4f, 1.0f);
        } else if (p.type == PickupType::AegisShield) {
            // Aegis shield: bright heater shield with a cross boss.
            renderer_draw_rect(cx - 8.0f, cy - 10.0f, 16.0f, 12.0f, 0.55f, 0.82f, 1.0f, 0.96f);
            renderer_draw_triangle(cx - 8.0f, cy + 1.5f, cx + 8.0f, cy + 1.5f, cx, cy + 11.5f,
                                   0.55f, 0.82f, 1.0f, 0.96f);
            renderer_draw_rect(cx - 6.0f, cy - 8.0f, 12.0f, 2.0f, 0.92f, 0.98f, 1.0f, 0.85f);
            renderer_draw_rect(cx - 1.6f, cy - 6.5f, 3.2f, 11.0f, 0.16f, 0.30f, 0.50f, 0.95f);
            renderer_draw_rect(cx - 5.5f, cy - 2.0f, 11.0f, 3.0f, 0.16f, 0.30f, 0.50f, 0.95f);
        }
    }
}
