#pragma once

#include "bullet.h"
#include "effects.h"
#include "player.h" // for Platform

static const int MAX_ENEMIES = 16;

// Multi-section flying mekacentipede: a head plus a chain of body sections
// and a thruster tail, each with its own health and hitbox.
static const int MAX_CENTIPEDE_SEGMENTS = 8;

enum class EnemyType : int {
    Walker,  // patrols along the ground, contact damage
    Flyer,   // patrols back and forth in the air on a vertical bob
    Turret,  // stationary, periodically fires bullets at the player
    Centipede, // multi-section flying mech: chain of separately destructible parts
    Humanoid,  // dropship-delivered person: friendly settler or hostile void trooper
    Charger,   // heavy ground ram: rushes the player when they get close
    Bomber,    // hovering dive-bomber: periodically swoops at the player
    Warden,    // shielded orb cannon: fires radial bursts behind an energy shield
};

struct Enemy {
    EnemyType type;
    float x, y;
    float width, height;
    float velocityX, velocityY;
    bool onGround; // walker/turret: resting on a platform
    float groundConveyorX; // tractor belt speed under the enemy (px/s), 0 = none
    int health;
    int shield;          // warden: energy shield points absorbed before health
    bool active;
    float hitFlashTimer; // brief white flash when hit
    float patrolMinX, patrolMaxX;
    float baseY;         // flyer: center of vertical bob
    float bobTime;       // flyer: elapsed time for sine bob
    float fireTimer;     // turret: time until next shot

    bool isBeingPrinted;  // true while hanging at the printer, being revealed row by row
    float printProgress;  // 0..1, how much of the sprite has been revealed so far

    bool friendly;        // humanoid: true = harmless settler, false = hostile trooper
    bool cyborg;          // humanoid: true = solder cyborg dropped by the Borg cube (green-lit recolor)
    float facingX;        // humanoid: +1 facing right, -1 facing left (run/wave frames)
    int patrolDir;        // humanoid settler: +1/-1 direction of the next stroll
    float idleTimer;      // humanoid settler: time left waving or strolling

    // Centipede only: segment 0 is the head; followers chase the segment ahead.
    int segmentCount;
    float segX[MAX_CENTIPEDE_SEGMENTS];
    float segY[MAX_CENTIPEDE_SEGMENTS];
    int segHealth[MAX_CENTIPEDE_SEGMENTS];
    bool segAlive[MAX_CENTIPEDE_SEGMENTS];
    bool segmentsReady;   // false until the chain is laid out behind the head
    float hitFlashX, hitFlashY; // where the last impact spark should be drawn
};

struct EnemySystem {
    Enemy enemies[MAX_ENEMIES];
};

EnemySystem enemy_system_create();

// Spawned enemies start in the "being printed" state (isBeingPrinted = true,
// printProgress = 0) hanging at (x, y); the caller advances printProgress
// over time and clears isBeingPrinted once the reveal finishes and the
// enemy should start falling/acting normally.
void enemy_system_spawn_walker(EnemySystem& system, float x, float y, float patrolMinX, float patrolMaxX,
                                int health = 30);
void enemy_system_spawn_flyer(EnemySystem& system, float x, float y, float patrolMinX, float patrolMaxX,
                               int health = 30);
void enemy_system_spawn_turret(EnemySystem& system, float x, float y, int health = 30);
void enemy_system_spawn_charger(EnemySystem& system, float x, float y, float patrolMinX,
                                 float patrolMaxX, int health = 60);
void enemy_system_spawn_bomber(EnemySystem& system, float x, float y, float patrolMinX,
                                float patrolMaxX, int health = 45);
void enemy_system_spawn_warden(EnemySystem& system, float x, float y, float patrolMinX,
                                float patrolMaxX, int health = 45, int shield = 30);
void enemy_system_spawn_centipede(EnemySystem& system, float x, float y, float patrolMinX,
                                   float patrolMaxX, int segmentHealth = 20, int segments = 7);

// Dropship-delivered person, not printed: starts active immediately and drops
// under gravity onto the platform beneath it. Friendly settlers are harmless
// and cannot be hurt; hostile troopers walk their patrol and fire at the player.
void enemy_system_spawn_humanoid(EnemySystem& system, float x, float y, bool friendly,
                                  float patrolMinX, float patrolMaxX, int health = 40,
                                  bool cyborg = false);

// Returns the most recently spawned enemy (the one just created by one of
// the spawn functions above), or nullptr if none. Lets the printer finish
// configuring the enemy it just printed (e.g. clearing isBeingPrinted).
Enemy* enemy_system_get_last_spawned(EnemySystem& system);

// playerX/playerY are used by turrets to aim; pass the player's center.
// Walkers and turrets fall under gravity and rest on platforms; flyers ignore both.
void enemy_system_update(EnemySystem& system, BulletSystem& enemyBullets,
                          const Platform* platforms, int platformCount,
                          float deltaTime, float playerX, float playerY);

// Checks bullets against enemies, applies damage according to each bullet's
// upgrade (piercing passes through, explosive detonates for splash damage),
// deactivates spent bullets and dead enemies.
struct ParticleSystem;
void enemy_system_handle_bullet_hits(EnemySystem& system, BulletSystem& bullets,
                                      ExplosionSystem& explosions,
                                      ParticleSystem* particles = nullptr);

// Shared damage helpers so whips, grenades and blasts treat centipede
// sections consistently with bullets (a section can be destroyed on its own).
void enemy_system_damage(Enemy& enemy, int damage, ExplosionSystem* explosions = nullptr);
void enemy_system_damage_segment(Enemy& enemy, int index, int damage,
                                  ExplosionSystem* explosions = nullptr);
void enemy_system_area_damage(Enemy& enemy, float x, float y, float radius, int damage,
                               ExplosionSystem* explosions = nullptr);
bool enemy_system_melee_hit(Enemy& enemy, float x, float y, float width, float height,
                            int damage, ExplosionSystem* explosions = nullptr);
bool enemy_system_overlaps_box(const Enemy& enemy, float x, float y, float width, float height);

// Player stomp: while falling onto the top surface of an active foe (the
// player's feet were at prevBottomY before this frame's fall), deals damage
// and reports the contact point so the caller can bounce the player off it.
// Centipedes take the hit on whichever section was landed on.
bool enemy_system_stomp(EnemySystem& system, float px, float py, float pw, float ph,
                        float prevBottomY, int damage, ExplosionSystem& explosions,
                        float* outHitX, float* outHitY);

// Foe destruction notifications queued for the caller (used to roll pickup drops
// from defeated machines). "big" marks a centipede head / whole-machine kill.
// Pop returns false once the queue is empty.
void enemy_system_clear_drop_events();
bool enemy_system_pop_drop_event(float* outX, float* outY, bool* outBig);
