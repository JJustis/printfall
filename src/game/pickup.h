#pragma once

#include "bullet.h"
#include "player.h" // for Platform
#include "sprite.h"

// One-time-use drops from defeated machine foes:
//   Temp<upgrade>  - fires with that bullet upgrade for a limited number of shots
//   InkBomb        - stored charge, press G to detonate a blast around the player
//   AegisShield    - absorbs the next hit that would damage the player
//   SpaceChip      - floating mega credit chip, pure score; hangs far from platforms
enum class PickupType : int {
    TempSpread = 0,
    TempPiercing,
    TempBouncing,
    TempExplosive,
    TempMultiGrenade,
    TempLaser,
    TempArc,
    InkBomb,
    AegisShield,
    SpaceChip,
    Count,
};

static const int PICKUP_MAX = 12;
static const float PICKUP_SIZE = 24.0f;
static const float PICKUP_LIFETIME = 16.0f;   // seconds before an uncollected drop vanishes
static const float PICKUP_BLINK_TIME = 3.5f;  // flickers during the final moments

struct Pickup {
    bool active;
    PickupType type;
    float x, y;         // top-left of the pickup's box in world space
    float width, height;
    float velocityY;
    bool onGround;
    bool floating;      // space chip: hovers in open air and ignores gravity/platforms
    float age;
    float bobPhase;
};

struct PickupSystem {
    Pickup pickups[PICKUP_MAX];
};

PickupSystem pickup_system_create();
void pickup_system_clear(PickupSystem& system);

// Drops a pickup centered at (centerX, centerY), popped upward to settle.
void pickup_system_spawn(PickupSystem& system, PickupType type, float centerX, float centerY);

// Spawns a hovering drop that stays at (centerX, centerY) instead of falling.
void pickup_system_spawn_floating(PickupSystem& system, PickupType type, float centerX, float centerY);

// Falls under gravity, lands on the first solid platform top below it, expires.
void pickup_system_update(PickupSystem& system, const Platform* platforms, int platformCount,
                           float deltaTime);

// Collects the first pickup overlapping the given box (with a small magnet margin).
bool pickup_system_collect(PickupSystem& system, float px, float py, float pw, float ph,
                            PickupType* outType);

// Returns the bullet upgrade granted by a temp-upgrade pickup, or None for abilities.
BulletUpgrade pickup_bullet_upgrade(PickupType type);
const char* pickup_name(PickupType type);

// Draws all active drops in world space. upgradeIcons holds the seven 24x24
// bullet-upgrade icons indexed by (TempSpread..TempArc).
void pickup_draw(const PickupSystem& system, float elapsedTime,
                 const SpriteTexture* upgradeIcons);
