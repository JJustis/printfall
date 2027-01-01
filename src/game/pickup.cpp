#include "pickup.h"

#include <cmath>

#include "renderer.h"

static const float PICKUP_GRAVITY = 1300.0f;
static const float PICKUP_POP_SPEED = 260.0f;
static const float PICKUP_MAX_FALL_SPEED = 700.0f;
static const float PICKUP_MAGNET_MARGIN = 6.0f;
static const float SPACE_CHIP_SIZE = 28.0f;
static const float SPACE_CHIP_LIFETIME = 22.0f;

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

static Pickup* acquire_pickup_slot(PickupSystem& system) {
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
    return slot;
}

static void init_pickup(Pickup* slot, PickupType type, float centerX, float centerY) {
    *slot = {};
    slot->active = true;
    slot->type = type;
    slot->width = PICKUP_SIZE;
    slot->height = PICKUP_SIZE;
    slot->x = centerX - PICKUP_SIZE * 0.5f;
    slot->y = centerY - PICKUP_SIZE * 0.5f;
    slot->age = 0.0f;
    slot->bobPhase = (float)((int)(centerX * 7.0f + centerY * 3.0f) % 628) * 0.01f;
    if (type == PickupType::SpaceChip) {
        slot->width = SPACE_CHIP_SIZE;
        slot->height = SPACE_CHIP_SIZE;
        slot->x = centerX - SPACE_CHIP_SIZE * 0.5f;
        slot->y = centerY - SPACE_CHIP_SIZE * 0.5f;
    }
}

void pickup_system_spawn(PickupSystem& system, PickupType type, float centerX, float centerY) {
    Pickup* slot = acquire_pickup_slot(system);
    if (!slot) return;
    init_pickup(slot, type, centerX, centerY);
    slot->velocityY = -PICKUP_POP_SPEED;
    slot->onGround = false;
    slot->floating = false;
}

void pickup_system_spawn_floating(PickupSystem& system, PickupType type, float centerX, float centerY) {
    Pickup* slot = acquire_pickup_slot(system);
    if (!slot) return;
    init_pickup(slot, type, centerX, centerY);
    slot->velocityY = 0.0f;
    slot->onGround = false;
    slot->floating = true;
}

void pickup_system_update(PickupSystem& system, const Platform* platforms, int platformCount,
                           float deltaTime) {
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup& p = system.pickups[i];
        if (!p.active) continue;

        p.age += deltaTime;
        p.bobPhase += deltaTime;
        float lifetime = (p.type == PickupType::SpaceChip) ? SPACE_CHIP_LIFETIME : PICKUP_LIFETIME;
        if (p.age >= lifetime) {
            p.active = false;
            continue;
        }

        if (p.floating || p.onGround) continue;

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
        case PickupType::TempMultiGrenade: return BulletUpgrade::MultiGrenade;
        case PickupType::TempLaser:     return BulletUpgrade::Laser;
        case PickupType::TempArc:       return BulletUpgrade::Arc;
        default: return BulletUpgrade::None;
    }
}

const char* pickup_name(PickupType type) {
    switch (type) {
        case PickupType::TempSpread:    return "TEMP SPREAD";
        case PickupType::TempPiercing:  return "TEMP PIERCING";
        case PickupType::TempBouncing:  return "TEMP BOUNCING";
        case PickupType::TempExplosive: return "TEMP EXPLOSIVE";
        case PickupType::TempMultiGrenade: return "TEMP MULTI";
        case PickupType::TempLaser:     return "TEMP LASER";
        case PickupType::TempArc:       return "TEMP ARC";
        case PickupType::InkBomb:       return "INK BOMB";
        case PickupType::AegisShield:   return "AEGIS SHIELD";
        case PickupType::SpaceChip:     return "SPACE CREDIT";
        default: return "";
    }
}

static void pickup_colors(PickupType type, float* r, float* g, float* b) {
    switch (type) {
        case PickupType::TempSpread:    *r = 0.55f; *g = 0.85f; *b = 1.0f;  break;
        case PickupType::TempPiercing:  *r = 0.40f; *g = 1.0f;  *b = 0.90f; break;
        case PickupType::TempBouncing:  *r = 0.50f; *g = 1.0f;  *b = 0.55f; break;
        case PickupType::TempExplosive: *r = 1.0f;  *g = 0.62f; *b = 0.22f; break;
        case PickupType::TempMultiGrenade: *r = 1.0f; *g = 0.50f; *b = 0.25f; break;
        case PickupType::TempLaser:     *r = 0.35f; *g = 0.95f; *b = 1.0f;  break;
        case PickupType::TempArc:       *r = 1.0f;  *g = 0.90f; *b = 0.35f; break;
        case PickupType::InkBomb:       *r = 1.0f;  *g = 0.38f; *b = 0.62f; break;
        case PickupType::AegisShield:   *r = 0.45f; *g = 0.80f; *b = 1.0f;  break;
        case PickupType::SpaceChip:     *r = 1.0f;  *g = 0.84f; *b = 0.30f; break;
        default: *r = 1.0f; *g = 1.0f; *b = 1.0f; break;
    }
}

void pickup_draw(const PickupSystem& system, float elapsedTime,
                 const SpriteTexture* upgradeIcons) {
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup& p = system.pickups[i];
        if (!p.active) continue;

        // Flicker during the final seconds before a drop vanishes.
        float lifetime = (p.type == PickupType::SpaceChip) ? SPACE_CHIP_LIFETIME : PICKUP_LIFETIME;
        if (p.age > lifetime - PICKUP_BLINK_TIME) {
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
            if (iconIndex > 6) iconIndex = 6;
            const SpriteTexture& icon = upgradeIcons[iconIndex];
            float scale = 1.0f; // 24px art -> 24px
            float ix = cx - (float)icon.width * scale * 0.5f;
            float iy = cy - (float)icon.height * scale * 0.5f;
            sprite_draw(icon, ix, iy, scale, false);
        } else if (p.type == PickupType::SpaceChip) {
            // Space credit mega chip: chunky gold octagon with a glowing cyan
            // credit glyph, contact notches and a sweeping shine.
            float chipPulse = 0.5f + 0.5f * std::sin(elapsedTime * 4.0f + p.bobPhase);
            renderer_draw_circle(cx, cy, 22.0f + chipPulse * 3.0f, 1.0f, 0.82f, 0.30f, 0.16f + 0.08f * chipPulse);
            // Dark outline silhouette.
            renderer_draw_rect(cx - 14.0f, cy - 10.0f, 28.0f, 20.0f, 0.06f, 0.05f, 0.10f, 1.0f);
            renderer_draw_rect(cx - 10.0f, cy - 14.0f, 20.0f, 28.0f, 0.06f, 0.05f, 0.10f, 1.0f);
            // Gold body (chamfered octagon built from pixel blocks).
            renderer_draw_rect(cx - 12.0f, cy - 8.0f, 24.0f, 16.0f, 1.0f, 0.80f, 0.26f, 1.0f);
            renderer_draw_rect(cx - 8.0f, cy - 12.0f, 16.0f, 24.0f, 1.0f, 0.80f, 0.26f, 1.0f);
            // Bevel highlights top/left, shade bottom/right.
            renderer_draw_rect(cx - 8.0f, cy - 12.0f, 16.0f, 2.0f, 1.0f, 0.96f, 0.62f, 0.95f);
            renderer_draw_rect(cx - 12.0f, cy - 8.0f, 2.0f, 16.0f, 1.0f, 0.96f, 0.62f, 0.95f);
            renderer_draw_rect(cx - 8.0f, cy + 10.0f, 16.0f, 2.0f, 0.72f, 0.50f, 0.12f, 1.0f);
            renderer_draw_rect(cx + 10.0f, cy - 8.0f, 2.0f, 16.0f, 0.72f, 0.50f, 0.12f, 1.0f);
            // Contact notches around the rim.
            renderer_draw_rect(cx - 2.0f, cy - 14.0f, 4.0f, 2.0f, 0.70f, 0.48f, 0.10f, 1.0f);
            renderer_draw_rect(cx - 2.0f, cy + 12.0f, 4.0f, 2.0f, 0.70f, 0.48f, 0.10f, 1.0f);
            renderer_draw_rect(cx - 14.0f, cy - 2.0f, 2.0f, 4.0f, 0.70f, 0.48f, 0.10f, 1.0f);
            renderer_draw_rect(cx + 12.0f, cy - 2.0f, 2.0f, 4.0f, 0.70f, 0.48f, 0.10f, 1.0f);
            // Dark core panel + cyan credit glyph.
            renderer_draw_rect(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 0.06f, 0.09f, 0.16f, 0.96f);
            renderer_draw_rect(cx - 5.0f, cy - 5.0f, 10.0f, 2.0f, 0.42f, 0.95f, 1.0f, 1.0f);
            renderer_draw_rect(cx - 5.0f, cy - 5.0f, 2.0f, 10.0f, 0.42f, 0.95f, 1.0f, 1.0f);
            renderer_draw_rect(cx - 5.0f, cy + 3.0f, 10.0f, 2.0f, 0.42f, 0.95f, 1.0f, 1.0f);
            renderer_draw_rect(cx - 1.0f, cy - 1.0f, 4.0f, 2.0f, 0.90f, 1.0f, 1.0f, 0.95f);
            // Diagonal shine sweeping across the chip face.
            float sweep = std::fmod(elapsedTime * 0.8f + p.bobPhase, 1.6f) / 1.6f;
            float shineX = cx - 12.0f + sweep * 24.0f;
            if (shineX > cx - 10.0f && shineX < cx + 10.0f) {
                renderer_draw_rect(shineX - 1.0f, cy - 10.0f, 2.0f, 20.0f, 1.0f, 1.0f, 1.0f, 0.28f);
            }
            // Orbiting gold pixel sparks.
            for (int k = 0; k < 4; k++) {
                float ang = elapsedTime * 2.2f + (float)k * 1.5707963f + p.bobPhase;
                float ox = cx + std::cos(ang) * 20.0f;
                float oy = cy + std::sin(ang) * 20.0f;
                renderer_draw_rect(ox - 2.0f, oy - 2.0f, 4.0f, 4.0f, 1.0f, 0.92f, 0.45f, 0.9f);
            }
            // Twinkling cross sparkle at the top-right corner.
            if (chipPulse > 0.55f) {
                float sx = cx + 12.0f;
                float sy = cy - 13.0f;
                renderer_draw_rect(sx - 1.0f, sy - 4.0f, 2.0f, 8.0f, 1.0f, 1.0f, 0.85f, (chipPulse - 0.55f) / 0.45f);
                renderer_draw_rect(sx - 4.0f, sy - 1.0f, 8.0f, 2.0f, 1.0f, 1.0f, 0.85f, (chipPulse - 0.55f) / 0.45f);
            }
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
