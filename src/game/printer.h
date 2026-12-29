#pragma once

#include <vector>
#include "enemy.h"
#include "player.h" // for Platform

// Screen-top layout of the printer head, in pixels below the top of the screen.
static constexpr float PRINTER_GANTRY_HEIGHT = 64.0f;
static constexpr float PRINTER_HEAD_TOP_OFFSET = 16.0f;
static constexpr float PRINTER_NOZZLE_OFFSET_Y = 112.0f;

// The printer is pinned near the top of the screen and sweeps left-right,
// printing new platforms below itself as the player climbs, so the level
// is built just ahead of the player rather than pre-placed.
struct Printer {
    float x;               // world x, swept back and forth
    float sweepDirection;   // +1 or -1
    float nextPrintWorldY;  // world y of the next platform to print (decreases as player climbs)
    float printInterval;
    float printTimer;
    float enemySpawnTimer;
    float bobTime;

    Enemy* printingEnemy;  // the enemy currently being revealed, or nullptr
    float printingElapsed; // seconds into the current enemy's reveal

    // Platform currently being materialized (bottom-up) under the nozzle.
    bool hasPendingPlatform;
    Platform pendingPlatform;
    float printProgress;   // 0..1
};

Printer printer_create(float startX, float startWorldY);

// Sweeps the printer head back and forth and advances its bob timer without
// printing anything. Used during the boss phase when the printer pauses.
void printer_sweep(Printer& printer, float shaftWidth, float deltaTime);

// cameraTopWorldY is the world-space y of the top edge of the screen; the
// printer stays pinned just below it. Advances the currently printing
// platform (or starts printing the next one), appends finished platforms to
// `platforms` and spawns enemies into `enemies` over time. `level` scales
// difficulty: higher levels print more hazards and spawn tougher, more
// frequent enemies.
void printer_update(Printer& printer, std::vector<Platform>& platforms, EnemySystem& enemies,
                     float cameraTopWorldY, float shaftWidth, float playerX, float playerY,
                     int level, float deltaTime);
