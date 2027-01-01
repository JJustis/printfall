#include "dropship.h"

#include <cmath>

#include "renderer.h"

static const float SHIP_NEAR_SCALE = 2.0f;       // sprite scale when hovering close
static const float SHIP_FAR_SCALE = 0.30f;       // sprite scale when small in the stars
static const float SHIP_ENTER_SPEED = 330.0f;    // rough on-screen speed while descending
static const float SHIP_HOVER_TIME = 0.9f;
static const float SHIP_DROP_TIME = 0.38f;
static const float SHIP_HOVER_HEIGHT = 98.0f;    // hover gap above the platform top
static const float SHIP_EDGE_MARGIN = 46.0f;     // stay this far inside the platform edges
static const float SHIP_MIN_PLATFORM_WIDTH = 62.0f;
static const float SHIP_VIEW_WIDTH = 720.0f;     // the shaft never scrolls horizontally

static const float SHIP_NEAR_PLAYER = 470.0f;    // farthest platform below the player
static const float SHIP_MIN_HEIGHT_GAP = 56.0f;  // don't deliver to the player's own platform
static const float SHIP_FRIENDLY_CHANCE = 0.55f;
static const int SHIP_MAX_ACTIVE_HUMANOIDS = 2;  // cap crowd size on screen
static const float SHIP_LEAVE_SPEED = 360.0f;

// Sprite center inside the 36x24 grid (used to place the hull around x/y).
static const float SHIP_ART_CENTER_X = 18.0f;
static const float SHIP_ART_CENTER_Y = 11.0f;

DropshipSystem dropship_system_create(unsigned int seed) {
    DropshipSystem system = {};
    for (int i = 0; i < MAX_DROPSHIPS; i++) {
        system.ships[i].active = false;
    }
    system.rng = seed ? seed : 0x1D0D51Du;
    system.spawnTimer = 6.0f;
    system.spawnIntervalMin = 18.0f;
    system.spawnIntervalMax = 30.0f;
    return system;
}

void dropship_system_clear(DropshipSystem& system) {
    for (int i = 0; i < MAX_DROPSHIPS; i++) {
        system.ships[i].active = false;
        system.ships[i].state = DropshipState::Inactive;
    }
}

static float ship_rand01(unsigned int& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float)(state & 0xFFFFFFu) / (float)0xFFFFFFu;
}

static float clampf(float value, float lo, float hi) {
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

static float smooth01(float u) {
    if (u < 0.0f) u = 0.0f;
    if (u > 1.0f) u = 1.0f;
    return u * u * (3.0f - 2.0f * u);
}

static void dispatch_ship(DropshipSystem& system, const Enemy* enemies,
                          const Platform* platforms, int platformCount,
                          float playerY, float cameraY, float viewHeight) {
    Dropship* ship = nullptr;
    for (int i = 0; i < MAX_DROPSHIPS; i++) {
        if (!system.ships[i].active) {
            ship = &system.ships[i];
            break;
        }
    }
    if (!ship) return;

    // Only count people near the player: those left behind on the climb don't
    // block new arrivals.
    int humanoidsNearby = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy& e = enemies[i];
        if (!e.active || e.type != EnemyType::Humanoid) continue;
        if (std::fabs((e.y + e.height) - (playerY + 16.0f)) < 650.0f) humanoidsNearby++;
    }
    if (humanoidsNearby >= SHIP_MAX_ACTIVE_HUMANOIDS) {
        system.spawnTimer = 4.0f;
        return;
    }

    // Pick a visible solid platform at a height near the player (within reach,
    // but not the one the player is standing on), using reservoir sampling.
    float playerFeetY = playerY + 16.0f;
    float viewTop = cameraY + 168.0f; // keep hover points clear of the HUD
    float viewBottom = cameraY + viewHeight - 110.0f;
    int chosen = -1;
    int seen = 0;
    for (int i = 0; i < platformCount; i++) {
        const Platform& p = platforms[i];
        if (p.broken || p.type != PlatformType::Normal) continue;
        if (p.width < SHIP_MIN_PLATFORM_WIDTH) continue;
        if (p.y < viewTop || p.y > viewBottom) continue;
        float gap = playerFeetY - p.y; // positive when the platform is above the player
        if (std::fabs(gap) < SHIP_MIN_HEIGHT_GAP) continue;
        if (gap < -SHIP_NEAR_PLAYER || gap > SHIP_NEAR_PLAYER) continue;
        seen++;
        if ((int)(ship_rand01(system.rng) * (float)seen) == 0) {
            chosen = i;
        }
    }
    if (chosen < 0) {
        system.spawnTimer = 1.2f; // nothing suitable on screen yet, look again soon
        return;
    }

    const Platform& plat = platforms[chosen];
    float minX = plat.x + SHIP_EDGE_MARGIN;
    float maxX = plat.x + plat.width - SHIP_EDGE_MARGIN;
    if (maxX < minX) {
        minX = maxX = plat.x + plat.width * 0.5f;
    }
    float targetX = minX + ship_rand01(system.rng) * (maxX - minX);
    float targetY = plat.y - SHIP_HOVER_HEIGHT;

    // Appear small among the background stars in the upper part of the view,
    // off to one side, then grow as it descends toward the hover point.
    float side = ship_rand01(system.rng) < 0.5f ? -1.0f : 1.0f;
    float startX = targetX + side * (200.0f + ship_rand01(system.rng) * 240.0f);
    startX = clampf(startX, 50.0f, SHIP_VIEW_WIDTH - 50.0f);
    float startY = cameraY + 34.0f + ship_rand01(system.rng) * viewHeight * 0.26f;

    float dist = std::sqrt((targetX - startX) * (targetX - startX) +
                           (targetY - startY) * (targetY - startY));

    *ship = {};
    ship->active = true;
    ship->state = DropshipState::Entering;
    ship->x = startX;
    ship->y = startY;
    ship->startX = startX;
    ship->startY = startY;
    ship->targetX = targetX;
    ship->targetY = targetY;
    ship->scale = SHIP_FAR_SCALE;
    ship->enterDuration = clampf(dist / SHIP_ENTER_SPEED, 1.0f, 2.3f);
    ship->glowPhase = ship_rand01(system.rng) * 6.2831853f;
    ship->facingLeft = targetX < startX;
    ship->friendly = ship_rand01(system.rng) < SHIP_FRIENDLY_CHANCE;
    ship->platformX = plat.x;
    ship->platformY = plat.y;
    ship->platformWidth = plat.width;
}

void dropship_system_update(DropshipSystem& system, EnemySystem& enemies,
                            const Platform* platforms, int platformCount,
                            float deltaTime, float playerX, float playerY,
                            float cameraY, float viewHeight) {
    (void)playerX;
    system.elapsed += deltaTime;
    system.spawnTimer -= deltaTime;
    if (system.spawnTimer <= 0.0f) {
        system.spawnTimer = system.spawnIntervalMin +
                            ship_rand01(system.rng) *
                                (system.spawnIntervalMax - system.spawnIntervalMin);
        dispatch_ship(system, enemies.enemies, platforms, platformCount, playerY, cameraY, viewHeight);
    }

    for (int i = 0; i < MAX_DROPSHIPS; i++) {
        Dropship& ship = system.ships[i];
        if (!ship.active) continue;
        ship.age += deltaTime;

        if (ship.state == DropshipState::Entering) {
            ship.stateTimer += deltaTime;
            float u = clampf(ship.stateTimer / ship.enterDuration, 0.0f, 1.0f);
            float e = smooth01(u);
            ship.x = ship.startX + (ship.targetX - ship.startX) * e;
            // Slight glide arc so the approach doesn't feel like a straight rail.
            ship.y = ship.startY + (ship.targetY - ship.startY) * e -
                     std::sin(u * 3.14159265f) * 14.0f;
            // Depth cue: exponential growth reads as a steady approach from far away.
            ship.scale = SHIP_FAR_SCALE * std::pow(SHIP_NEAR_SCALE / SHIP_FAR_SCALE, u);
            if (std::fabs(ship.targetX - ship.startX) > 4.0f) {
                ship.facingLeft = ship.targetX < ship.startX;
            }
            if (u >= 1.0f) {
                ship.x = ship.targetX;
                ship.y = ship.targetY;
                ship.scale = SHIP_NEAR_SCALE;
                ship.state = DropshipState::Hovering;
                ship.stateTimer = 0.0f;
            }
        } else if (ship.state == DropshipState::Hovering) {
            // Gentle station-keeping sway while the hatch opens.
            ship.x = ship.targetX + std::sin(ship.age * 2.3f + ship.glowPhase) * 2.5f;
            ship.y = ship.targetY + std::sin(ship.age * 3.1f + ship.glowPhase) * 2.0f;
            ship.scale = SHIP_NEAR_SCALE;
            ship.stateTimer += deltaTime;

            if (!ship.delivered && ship.stateTimer >= SHIP_DROP_TIME) {
                ship.delivered = true;
                const float humanoidWidth = 22.0f;
                float spawnX = ship.x - humanoidWidth * 0.5f;
                float minX = ship.platformX + 4.0f;
                float maxX = ship.platformX + ship.platformWidth - 4.0f - humanoidWidth;
                if (maxX < minX) maxX = minX;
                if (spawnX < minX) spawnX = minX;
                if (spawnX > maxX) spawnX = maxX;
                enemy_system_spawn_humanoid(enemies, spawnX, ship.y + 20.0f, ship.friendly,
                                             minX, ship.platformX + ship.platformWidth - 4.0f);
            }

            if (ship.stateTimer >= SHIP_HOVER_TIME) {
                ship.state = DropshipState::Leaving;
                ship.stateTimer = 0.0f;
                float dir = (ship.facingLeft) ? -1.0f : 1.0f;
                float exitX = clampf(ship.x + dir * (170.0f + ship_rand01(system.rng) * 140.0f),
                                     50.0f, SHIP_VIEW_WIDTH - 50.0f);
                float exitY = cameraY + 30.0f + ship_rand01(system.rng) * viewHeight * 0.24f;
                ship.exitX = exitX;
                ship.exitY = exitY;
                float dist = std::sqrt((exitX - ship.x) * (exitX - ship.x) +
                                       (exitY - ship.y) * (exitY - ship.y));
                ship.exitDuration = clampf(dist / SHIP_LEAVE_SPEED, 0.9f, 2.2f);
                if (std::fabs(exitX - ship.x) > 4.0f) ship.facingLeft = exitX < ship.x;
            }
        } else if (ship.state == DropshipState::Leaving) {
            ship.stateTimer += deltaTime;
            float u = clampf(ship.stateTimer / ship.exitDuration, 0.0f, 1.0f);
            float e = smooth01(u);
            ship.x = ship.targetX + (ship.exitX - ship.targetX) * e;
            ship.y = ship.targetY + (ship.exitY - ship.targetY) * e;
            // Shrink back into the distant starfield.
            ship.scale = SHIP_NEAR_SCALE * std::pow(SHIP_FAR_SCALE / SHIP_NEAR_SCALE, u);
            if (u >= 1.0f) {
                ship.active = false;
                ship.state = DropshipState::Inactive;
            }
        }
    }
}

void dropship_draw(const DropshipSystem& system, float elapsedTime,
                   const SpriteTexture& friendTexture, const SpriteTexture& foeTexture) {
    for (int i = 0; i < MAX_DROPSHIPS; i++) {
        const Dropship& ship = system.ships[i];
        if (!ship.active) continue;

        float x = ship.x;
        float y = ship.y;
        float s = ship.scale;
        float accentR = ship.friendly ? 0.35f : 1.0f;
        float accentG = ship.friendly ? 0.92f : 0.45f;
        float accentB = ship.friendly ? 1.0f : 0.30f;

        // Glow halo behind the hull (stronger when close).
        if (s > 0.6f) {
            float glowA = clampf((s - 0.6f) / 1.4f, 0.0f, 1.0f);
            renderer_draw_circle(x, y + 2.0f * s, 24.0f * s, accentR, accentG, accentB, 0.08f * glowA);
            // Antigrav hover glow pulsing under the belly strip.
            float hover = 0.72f + 0.28f * std::sin(elapsedTime * 18.0f + ship.glowPhase);
            renderer_draw_circle(x + 1.0f * s, y + 8.4f * s, 16.0f * s, accentR, accentG, accentB,
                                 0.12f * glowA * hover);
            for (int k = -1; k <= 1; k++) {
                renderer_draw_rect(x + (1.0f + (float)k * 6.0f) * s - 2.0f * s, y + 8.8f * s,
                                   4.0f * s, 2.0f * s, accentR, accentG, accentB,
                                   (0.30f + 0.40f * hover) * glowA);
            }
        }

        // Warp-in twinkle: the ship "resolves" out of a background star.
        if (ship.state == DropshipState::Entering && ship.age < 0.45f) {
            float f = 1.0f - ship.age / 0.45f;
            renderer_draw_circle(x, y, 2.0f + (1.0f - f) * 8.0f, accentR, accentG, accentB, 0.22f * f);
            renderer_draw_circle(x, y, 1.5f + (1.0f - f) * 3.0f, 1.0f, 1.0f, 1.0f, 0.85f * f);
            renderer_draw_rect(x - 12.0f * (1.0f - f) - 3.0f, y - 1.0f, 10.0f * f + 6.0f, 2.0f,
                               1.0f, 0.97f, 0.9f, 0.55f * f);
            renderer_draw_rect(x - 1.0f, y - 12.0f * (1.0f - f) - 3.0f, 2.0f, 10.0f * f + 6.0f,
                               1.0f, 0.97f, 0.9f, 0.45f * f);
        }

        // Release beam: pixel column that flickers down to the platform top.
        if (ship.state == DropshipState::Hovering && ship.delivered) {
            float beamTop = y + 8.0f * s;
            float beamBottom = ship.platformY;
            float span = beamBottom - beamTop;
            if (span > 4.0f) {
                float fade = 1.0f;
                float u = (ship.stateTimer - SHIP_DROP_TIME) / (SHIP_HOVER_TIME - SHIP_DROP_TIME);
                if (u > 0.6f) fade = 1.0f - (u - 0.6f) / 0.4f * 0.7f;
                if (fade < 0.0f) fade = 0.0f;
                int rows = (int)(span / 6.0f) + 1;
                for (int r = 0; r < rows; r++) {
                    float t = (float)r / (float)(rows > 1 ? rows - 1 : 1);
                    float by = beamTop + t * span;
                    float halfW = 7.0f + t * 14.0f;
                    float flick = 0.7f + 0.3f * std::sin(elapsedTime * 26.0f + (float)r * 0.9f);
                    renderer_draw_rect(x - halfW, by, halfW * 2.0f, 3.0f,
                                       accentR, accentG, accentB, 0.13f * flick * fade);
                    if ((r & 1) == 0) {
                        renderer_draw_rect(x - 2.0f, by, 4.0f, 3.0f, accentR, accentG, accentB,
                                           0.45f * flick * fade);
                    }
                }
            }
        }

        // Ion thruster flame out of the rear nozzle (grid ~(2,12.5)).
        float flick = 0.72f + 0.28f * std::sin(elapsedTime * 34.0f + ship.glowPhase);
        float thrust = (ship.state == DropshipState::Hovering) ? 0.75f : 1.35f;
        float fs = s * thrust * flick;
        float back = ship.facingLeft ? 1.0f : -1.0f; // +x is behind the ship if it faces left
        float ex = x + back * 16.0f * s;
        float ey = y + 1.5f * s;
        renderer_draw_circle(ex, ey, 7.5f * fs, 1.0f, 0.42f, 0.14f, 0.55f);
        renderer_draw_circle(ex + back * 4.0f * fs, ey, 4.5f * fs, 1.0f, 0.80f, 0.35f, 0.9f);
        renderer_draw_circle(ex + back * 8.0f * fs, ey, 2.4f * fs, 1.0f, 0.97f, 0.75f, 0.95f);
        // Exhaust pressure puffs as hard pixels.
        renderer_draw_rect(ex + back * 11.0f * fs - 1.5f, ey - 1.5f, 3.0f, 3.0f,
                           1.0f, 0.55f, 0.2f, 0.8f * flick);

        // Hull sprite, nearest-neighbour scaled from its pixel art.
        const SpriteTexture& tex = ship.friendly ? friendTexture : foeTexture;
        float drawX = x - (float)tex.width * 0.5f * s;
        float drawY = y - SHIP_ART_CENTER_Y * s;
        sprite_draw(tex, drawX, drawY, s, ship.facingLeft);

        // Small nav-light blink at the tail fin (grid ~(10,1)).
        float blink = 0.5f + 0.5f * std::sin(elapsedTime * 8.0f + ship.glowPhase);
        float lx = x + (ship.facingLeft ? -1.0f : 1.0f) * 8.0f * s;
        float ly = y - 10.0f * s;
        renderer_draw_rect(lx - 1.5f, ly - 1.5f, 3.0f, 3.0f, 1.0f, 0.35f, 0.3f, 0.35f + 0.65f * blink);
    }
}
