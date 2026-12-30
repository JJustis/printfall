#pragma once

#include "enemy.h"
#include "player.h" // for Platform
#include "sprite.h"

// Crew transports that drop in out of the deep-space backdrop: each ship
// appears small among the background stars, grows as it descends toward the
// player's altitude, hovers over a platform near the player, releases one
// person, then shrinks back out into the starfield. Passengers are either
// friendly Void Settlers or hostile Void Troopers (EnemyType::Humanoid).
static const int MAX_DROPSHIPS = 3;

enum class DropshipState { Inactive, Entering, Hovering, Leaving };

struct Dropship {
    bool active;
    DropshipState state;
    float x, y;             // hull center in world space
    float scale;            // sprite scale; grows from far (0.3) to near (2.0)
    float startX, startY;   // where it appears in the starfield
    float targetX, targetY; // hover point above the chosen platform
    float exitX, exitY;     // where it recedes back among the stars
    float stateTimer;
    float enterDuration, exitDuration;
    float age;
    float glowPhase;
    bool facingLeft;
    bool friendly;          // true = passenger is a friendly settler
    bool delivered;         // passenger released yet
    float platformX, platformY, platformWidth; // target platform for the beam/patrol
};

struct DropshipSystem {
    Dropship ships[MAX_DROPSHIPS];
    float spawnTimer;
    float spawnIntervalMin, spawnIntervalMax;
    float elapsed;
    unsigned int rng;
};

DropshipSystem dropship_system_create(unsigned int seed);
void dropship_system_clear(DropshipSystem& system);

// Advances ships and periodically dispatches new ones. playerX/playerY are the
// player's center; cameraY is the world y of the view's top edge and
// viewHeight its height in world units. Only call while the player is climbing.
void dropship_system_update(DropshipSystem& system, EnemySystem& enemies,
                            const Platform* platforms, int platformCount,
                            float deltaTime, float playerX, float playerY,
                            float cameraY, float viewHeight);

// Draws all active ships in world space using the pixel-art livery textures,
// plus small pixel effects: warp-in flash, engine flames and the release beam.
void dropship_draw(const DropshipSystem& system, float elapsedTime,
                   const SpriteTexture& friendTexture, const SpriteTexture& foeTexture);
