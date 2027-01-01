#include "printer.h"
#include "audio.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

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
    printer.enemySpawnTimer = getenv("PRINTFALL_TEST_FOE") ? 0.6f : ENEMY_SPAWN_INTERVAL;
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
    int normalWeight = 30 - extraHazard;
    if (normalWeight < 16) normalWeight = 16;
    int bouncyWeight = 11;
    int breakableWeight = 10;
    int movingWeight = 9;
    int tractorWeight = 9;
    int iceWeight = 9;
    int boostWeight = 8;
    int balanceWeight = 7;
    int spikesWeight = 4 + extraHazard / 2;

    if (getenv("PRINTFALL_TEST_PLATFORMS")) {
        static int testCycle = 0;
        int pick = testCycle++ % 5;
        if (pick == 0) {
            platform.type = PlatformType::Tractor;
            platform.tractorSpeed = 110.0f;
        } else if (pick == 1) {
            platform.type = PlatformType::Ice;
        } else if (pick == 2) {
            platform.type = PlatformType::Boost;
        } else if (pick == 3) {
            platform.type = PlatformType::Balance;
        } else {
            platform.type = PlatformType::Normal;
        }
    } else {
    int roll = rand() % 100;
    int acc = normalWeight;
    if (roll < acc) {
        platform.type = PlatformType::Normal;
    } else if (roll < (acc += bouncyWeight)) {
        platform.type = PlatformType::Bouncy;
    } else if (roll < (acc += breakableWeight)) {
        platform.type = PlatformType::Breakable;
    } else if (roll < (acc += movingWeight)) {
        platform.type = PlatformType::Moving;
        platform.moveMinX = 0.0f;
        platform.moveMaxX = shaftWidth;
        platform.moveVelocityX = 80.0f + (float)(level - 1) * 15.0f;
    } else if (roll < (acc += tractorWeight)) {
        platform.type = PlatformType::Tractor;
        float speed = 85.0f + (float)(level - 1) * 12.0f;
        if (speed > 170.0f) speed = 170.0f;
        platform.tractorSpeed = (rand() % 2 == 0) ? speed : -speed;
    } else if (roll < (acc += iceWeight)) {
        platform.type = PlatformType::Ice;
    } else if (roll < (acc += boostWeight)) {
        platform.type = PlatformType::Boost;
    } else if (roll < (acc += balanceWeight)) {
        platform.type = PlatformType::Balance;
    } else if (roll < (acc += spikesWeight)) {
        platform.type = PlatformType::Spikes;
    } else {
        platform.type = PlatformType::Popup;
        platform.popTimer = 0.0f;
    }
    }

    printer.pendingPlatform = platform;
    printer.hasPendingPlatform = true;
    printer.printProgress = 0.0f;
    audio_play(Sfx::Printer, 0.8f);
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
            static const char* forceFoe = getenv("PRINTFALL_TEST_FOE");
            // The multi-section mekacentipede becomes more common deeper in the climb.
            int centipedeChance = 12 + (level - 1) * 3;
            if (centipedeChance > 30) centipedeChance = 30;
            if (forceCentipede) centipedeChance = 100;
            int roll = rand() % 100;

            // Higher-level specialists unlock deeper in the climb.
            int chargerChance = (level >= 2) ? 12 + (level - 2) * 4 : 0;
            if (chargerChance > 24) chargerChance = 24;
            int bomberChance = (level >= 3) ? 12 + (level - 3) * 4 : 0;
            if (bomberChance > 24) bomberChance = 24;
            int wardenChance = (level >= 4) ? 10 + (level - 4) * 5 : 0;
            if (wardenChance > 25) wardenChance = 25;

            int forced = 0; // 0 none, 1 charger, 2 bomber, 3 warden
            if (forceFoe) {
                if (strcmp(forceFoe, "charger") == 0) forced = 1;
                else if (strcmp(forceFoe, "bomber") == 0) forced = 2;
                else if (strcmp(forceFoe, "warden") == 0) forced = 3;
            }

            float patrolMin = spawnX - 120.0f;
            float patrolMax = spawnX + 120.0f;
            if (patrolMin < 24.0f) patrolMin = 24.0f;
            if (patrolMax > shaftWidth - 24.0f) patrolMax = shaftWidth - 24.0f;
            if (patrolMax - patrolMin < 60.0f) {
                patrolMin = 24.0f;
                patrolMax = shaftWidth - 24.0f;
            }

            int foeRoll = forced ? 0 : rand() % 100;
            if (forced == 1 || (!forceFoe && roll >= centipedeChance && foeRoll < chargerChance)) {
                enemy_system_spawn_charger(enemies, spawnX, spawnY, patrolMin, patrolMax, enemyHealth * 2);
            } else if (forced == 2 || (!forceFoe && roll >= centipedeChance && foeRoll < chargerChance + bomberChance)) {
                enemy_system_spawn_bomber(enemies, spawnX, spawnY, patrolMin, patrolMax, enemyHealth + 5);
            } else if (forced == 3 || (!forceFoe && roll >= centipedeChance && foeRoll < chargerChance + bomberChance + wardenChance)) {
                int wardenShield = 20 + (level - 4) * 10;
                if (wardenShield < 20) wardenShield = 20;
                enemy_system_spawn_warden(enemies, spawnX, spawnY, patrolMin, patrolMax,
                                           enemyHealth + 10, wardenShield);
            } else if (roll < centipedeChance) {
                int sectionHealth = 20 + (level - 1) * 6;
                int segments = 5 + ((level - 1) % 3);
                if (segments > 7) segments = 7;
                enemy_system_spawn_centipede(enemies, spawnX, spawnY, 24.0f, shaftWidth - 24.0f,
                                             sectionHealth, segments);
            } else {
                int kind = rand() % 3;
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
            audio_play(Sfx::Printer);
        }
    }
}
