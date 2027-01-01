#pragma once

#include "bullet.h"
#include "effects.h"

// Seven bosses, one per level, each with its own attack cycle and weak point.
//   THE PRINTER     - the corrupted print head: core opens in timed windows at the top.
//   THE EMBOSSER    - a hydraulic stamping press: tracks the player, slams down,
//                     then exposes its red-hot die plate while it cools.
//   INK HYDRA       - three swinging nozzle pods spray ink volleys; after the
//                     barrage they vent steam and expose the glowing ink heart.
//   THE SHREDDER    - a twin saw-blade carriage: fires spinning blades and cutting
//                     beams, then overheats and exposes its motor core.
//   THE LASER POINTER - a print-head carriage (the same head that lays down the
//                     platforms) riding a gantry rail: a red laser pointer sight
//                     chases the player and fires; the lens iris opens to expose
//                     its white-hot laser core.
//   THE MORTAR POD  - a hanging grenade-launcher turret pod on a ceiling-rail
//                     trolley: it lobs arcing mortar shells at the player, then
//                     its hatch opens to expose the glowing pod core.
//   THE BORG CUBE   - a dark assimilation cube clamped to the printer's ceiling
//                     gantry: it drops solder cyborgs from its underside at a
//                     steady pace, then its core alcove opens to expose the
//                     reactor inside.
static const int BOSS_COUNT = 7;
static const int MAX_BOSS_SHOTS = 56;
static const int MAX_BOSS_HAZARDS = 8;
static const int MAX_BOSS_FX = 256;

enum class BossType : int {
    PrinterCore = 0,
    Embosser,
    InkHydra,
    Shredder,
    VoidLeviathan,
    VoidAngler,
    NebulaJelly,
    Count,
};

enum class BossState : int {
    Dormant = 0,
    CoreExposed,
    CoreReloading,
    EmbossAim,
    EmbossSlam,
    EmbossHold,
    EmbossRetract,
    EmbossCool,
    HydraBarrage,
    HydraVent,
    ShredderSweep,
    ShredderOverheat,
    LeviathanHunt,
    LeviathanExpose,
    AnglerHunt,
    AnglerBite,
    AnglerLure,
    JellyDrift,
    JellyExpose,
};

enum class BossShotType : int {
    InkOrb,
    SawBlade,
    Grenade,
};

struct BossShot {
    bool active;
    BossShotType type;
    float x, y;
    float velocityX, velocityY;
    float radius;
    float gravity;
    float lifetime;
    float spin;
    float spinSpeed;
    int damage;
    float r, g, b;
};

// A small square pixel particle (sparks, embers, smoke, ink drips) emitted by
// the boss machines.  Lives in the Boss so every update/draw stays decoupled
// from the game-loop particle system.
struct BossFxParticle {
    float x, y;
    float velocityX, velocityY;
    float life;
    float maxLife;
    float size;
    float gravity;
    float r, g, b;
};

// A body / beam / blade rectangle that hurts the player on contact while active.
struct BossHazard {
    bool active;
    float x, y, width, height;
    int damage;
};

struct Boss {
    BossType type;
    BossState state;
    int level;
    int health;
    int maxHealth;

    // Weak point center + size in world space (moves with the boss body).
    float x, y;
    float width, height;

    bool weakPointExposed;
    float exposureTimer;
    float exposureDuration;
    float phaseDamageDealt;
    float phaseDamageCap;
    float hitFlashTimer;

    // Fight-wide timers.
    float age;
    float stateTimer;
    float stateDuration;
    float cameraTopY;
    float shaftWidth;
    int burstIndex;

    // Body bounds in world space (used for death explosions).
    float bodyCenterX, bodyCenterY, bodyWidth, bodyHeight;

    // Shared movement / firing state.
    float moveX;
    float movePhase;
    float fireTimer;
    float secondaryTimer;

    // The Embosser's press block.
    float pressX, pressY;
    float pressFromX, pressFromY;
    float pressTargetX, pressTargetY;
    float pressRestY;
    float impactTimer;

    // Ink Hydra's nozzle pods.
    float headX[3], headY[3];
    float headRecoil[3];

    // The Borg cube's pending solder-cyborg drop (consumed by the game loop).
    bool dropPending;
    float dropX, dropY;

    // The Shredder's carriage, blades and cutting beams.
    float bladeX[2], bladeY[2];
    float bladeRadius;
    float spinAngle;
    float beamX[2];
    float beamCharge;
    float beamActive;

    BossShot shots[MAX_BOSS_SHOTS];
    BossHazard hazards[MAX_BOSS_HAZARDS];
    BossFxParticle fx[MAX_BOSS_FX];
    int fxCursor;
    float fxTimer;
};

BossType boss_type_for_level(int level);
const char* boss_name(BossType type);
void boss_accent_color(BossType type, float* r, float* g, float* b);
const char* boss_hint(const Boss& boss);

Boss boss_create(BossType type, int level);

// Puts the boss into its opening state for a fresh encounter.
void boss_begin_fight(Boss& boss);

// Advances the whole encounter: movement, attack patterns, shot motion,
// vulnerability windows and hazard regions. Call once per frame while fighting.
// printerX is only used by THE PRINTER so its core rides the sweeping carriage.
void boss_update(Boss& boss, float deltaTime, float cameraTopY, float shaftWidth,
                 float playerX, float playerY, float printerX);

// Applies damage, clamped by the remaining window cap and boss health.
int boss_damage(Boss& boss, int amount);

// Bullets overlapping the exposed weak point deal their damage and are consumed.
int boss_apply_bullet_hits(Boss& boss, BulletSystem& bullets, ExplosionSystem& explosions);

// Circular splash damage (grenades, whip) against the exposed weak point.
int boss_apply_area_damage(Boss& boss, float x, float y, float radius, int damage);

// Player-damage checks against the boss body hazards and projectiles.
// boss_shot_hits_player consumes the projectile it collides with.
bool boss_hazard_hits_player(const Boss& boss, float px, float py, float pw, float ph,
                              int* outDamage);
bool boss_shot_hits_player(Boss& boss, float px, float py, float pw, float ph,
                            int* outDamage);

void boss_clear_attacks(Boss& boss);
void boss_spawn_death_explosions(const Boss& boss, ExplosionSystem& explosions);

// Draws the body of every boss except THE PRINTER (which main.cpp builds from
// the printer sprites) and any boss projectiles.
void boss_draw(const Boss& boss);
void boss_draw_shots(const Boss& boss);

// Draws the boss's pixel particle effects (sparks, embers, smoke, ink drips).
// Call after drawing the boss body / shots (also for THE PRINTER, whose body
// is drawn by main.cpp).
void boss_draw_fx(const Boss& boss);
