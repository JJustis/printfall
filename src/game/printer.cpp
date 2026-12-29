#include "printer.h"

#include <cmath>
#include <cstdlib>

static const float PRINTER_SWEEP_SPEED = 90.0f;       // pixels per second, horizontal sweep
static const float PRINTER_SCREEN_MARGIN = 60.0f;      // margin to keep printer head on-screen while sweeping

static const float PLATFORM_VERTICAL_GAP = 140.0f;     // world-y distance between printed platforms
static const float PLATFORM_WIDTH = 180.0f;
static const float PLATFORM_HEIGHT = 24.0f;
static const float PRINT_INTERVAL = 1.6f;              // seconds between finished prints
static const float PLATFORM_PRINT_DURATION = 0.75f;    // seconds to materialize one platform

static const float ENEMY_SPAWN_INTERVAL = 5.0f;
static const float PRINT_REVEAL_DURATION = 1.0f; // seconds for the row-by-row cascade

Printer printer_create(float startX, float startWorldY) {
    Printer printer = {};
    printer.x = startX;
    printer.sweepDirection = 1.0f;
    printer.nextPrintWorldY = startWorldY;
    printer.printInterval = PRINT_INTERVAL;
    printer.printTimer = PRINT_INTERVAL;
    printer.enemySpawnTimer = ENEMY_SPAWN_INTERVAL;
    printer.bobTime = 0.0f;
    printer.printingEnemy = nullptr;
    printer.printingElapsed = 0.0f;
    printer.hasPendingPlatform = false;
    printer.printProgress = 0.0f;
    return printer;
}

void printer_sweep(Printer& printer, float shaftWidth, float deltaTime) {
    // Sweep left-right across the shaft, bouncing at the margins.
    printer.x += printer.sweepDirection * PRINTER_SWEEP_SPEED * deltaTime;
    if (printer.x < PRINTER_SCREEN_MARGIN) {
        printer.x = PRINTER_SCREEN_MARGIN;
        printer.sweepDirection = 1.0f;
    } else if (printer.x > shaftWidth - PRINTER_SCREEN_MARGIN) {
        printer.x = shaftWidth - PRINTER_SCREEN_MARGIN;
        printer.sweepDirection = -1.0f;
    }

    printer.bobTime += deltaTime;
}

static void begin_pending_platform(Printer& printer, float shaftWidth, int level) {
    float platformX = printer.x - PLATFORM_WIDTH * 0.5f;
    if (platformX < 0.0f) platformX = 0.0f;
    if (platformX + PLATFORM_WIDTH > shaftWidth) platformX = shaftWidth - PLATFORM_WIDTH;

    Platform platform;
    platform.x = platformX;
    platform.y = printer.nextPrintWorldY;
    platform.width = PLATFORM_WIDTH;
    platform.height = PLATFORM_HEIGHT;

    // Weighted roll: mostly normal platforms early on, shifting toward
    // hazard/special platforms at higher levels.
    int extraHazard = (level - 1) * 5;
    if (extraHazard > 30) extraHazard = 30;
    int normalWeight = 55 - extraHazard;
    if (normalWeight < 25) normalWeight = 25;
    int bouncyWeight = 13;
    int breakableWeight = 12;
    int movingWeight = 10;
    int spikesWeight = 5 + extraHazard / 2;

    int roll = rand() % 100;
    if (roll < normalWeight) {
        platform.type = PlatformType::Normal;
    } else if (roll < normalWeight + bouncyWeight) {
        platform.type = PlatformType::Bouncy;
    } else if (roll < normalWeight + bouncyWeight + breakableWeight) {
        platform.type = PlatformType::Breakable;
    } else if (roll < normalWeight + bouncyWeight + breakableWeight + movingWeight) {
        platform.type = PlatformType::Moving;
        platform.moveMinX = 0.0f;
        platform.moveMaxX = shaftWidth;
        platform.moveVelocityX = 80.0f + (float)(level - 1) * 15.0f;
    } else if (roll < normalWeight + bouncyWeight + breakableWeight + movingWeight + spikesWeight) {
        platform.type = PlatformType::Spikes;
    } else {
        platform.type = PlatformType::Popup;
        platform.popTimer = 0.0f;
    }

    printer.pendingPlatform = platform;
    printer.hasPendingPlatform = true;
    printer.printProgress = 0.0f;
}

void printer_update(Printer& printer, std::vector<Platform>& platforms, EnemySystem& enemies,
                     float cameraTopWorldY, float shaftWidth, float playerX, float playerY,
                     int level, float deltaTime) {
    (void)playerY;
    (void)playerX;

    // Keep repeating faster at higher levels while still leaving time between prints.
    float interval = PRINT_INTERVAL - (float)(level - 1) * 0.08f;
    if (interval < 1.1f) interval = 1.1f;
    printer.printInterval = interval;

    printer_sweep(printer, shaftWidth, deltaTime);

    if (printer.hasPendingPlatform) {
        printer.printProgress += deltaTime / PLATFORM_PRINT_DURATION;
        if (printer.printProgress >= 1.0f) {
            printer.printProgress = 1.0f;
            platforms.push_back(printer.pendingPlatform);
            printer.hasPendingPlatform = false;
            printer.nextPrintWorldY -= PLATFORM_VERTICAL_GAP;

            float rest = printer.printInterval - PLATFORM_PRINT_DURATION;
            if (rest < 0.2f) rest = 0.2f;
            printer.printTimer = rest;
        }
    } else {
        printer.printTimer -= deltaTime;
        if (printer.printTimer <= 0.0f) {
            begin_pending_platform(printer, shaftWidth, level);
        }
    }

    float nozzleWorldY = cameraTopWorldY + PRINTER_NOZZLE_OFFSET_Y;

    if (printer.printingEnemy != nullptr) {
        // An enemy is mid-reveal: keep it hanging from the nozzle and
        // advance how much of its sprite is visible.
        printer.printingElapsed += deltaTime;
        printer.printingEnemy->x = printer.x - printer.printingEnemy->width * 0.5f;
        printer.printingEnemy->y = nozzleWorldY + 4.0f;
        printer.printingEnemy->printProgress = printer.printingElapsed / PRINT_REVEAL_DURATION;

        if (printer.printingEnemy->printProgress >= 1.0f) {
            printer.printingEnemy->printProgress = 1.0f;
            printer.printingEnemy->isBeingPrinted = false; // reveal done, now drops and acts normally
            printer.printingEnemy = nullptr;
        }
    } else {
        printer.enemySpawnTimer -= deltaTime;
        if (printer.enemySpawnTimer <= 0.0f) {
            float spawnInterval = ENEMY_SPAWN_INTERVAL - (float)(level - 1) * 0.5f;
            if (spawnInterval < 1.8f) spawnInterval = 1.8f;
            printer.enemySpawnTimer = spawnInterval;

            int enemyHealth = 30 + (level - 1) * 10;

            float spawnX = printer.x;
            float spawnY = nozzleWorldY + 4.0f;

            static const bool forceCentipede = getenv("PRINTFALL_TEST_CENTIPEDE") != nullptr;
            // The multi-section mekacentipede becomes more common deeper in the climb.
            int centipedeChance = 12 + (level - 1) * 3;
            if (centipedeChance > 30) centipedeChance = 30;
            if (forceCentipede) centipedeChance = 100;
            int roll = rand() % 100;
            if (roll < centipedeChance) {
                int sectionHealth = 20 + (level - 1) * 6;
                int segments = 5 + ((level - 1) % 3);
                if (segments > 7) segments = 7;
                enemy_system_spawn_centipede(enemies, spawnX, spawnY, 24.0f, shaftWidth - 24.0f,
                                             sectionHealth, segments);
            } else {
                int kind = (roll - centipedeChance) % 3;
                if (kind == 0) {
                    enemy_system_spawn_walker(enemies, spawnX, spawnY, spawnX - 100.0f, spawnX + 100.0f, enemyHealth);
                } else if (kind == 1) {
                    enemy_system_spawn_flyer(enemies, spawnX, spawnY, spawnX - 120.0f, spawnX + 120.0f, enemyHealth);
                } else {
                    enemy_system_spawn_turret(enemies, spawnX, spawnY, enemyHealth);
                }
            }

            printer.printingEnemy = enemy_system_get_last_spawned(enemies);
            printer.printingElapsed = 0.0f;
        }
    }
}
