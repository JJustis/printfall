#include "boss.h"
#include "audio.h"
#include "boss_sprites.h"
#include "renderer.h"

#include <cmath>

static const float PI_F = 3.14159265f;
static const float TAU_F = 6.2831853f;
static const float HIT_FLASH_DURATION = 0.12f;

static const BossSpriteSet& sprites() { return boss_sprites_get(); }

static void spawn_fx(Boss& boss, float x, float y, float velocityX, float velocityY,
                     float life, float size, float r, float g, float b, float gravity);
static void burst_fx(Boss& boss, float x, float y, int count, float baseAngle, float cone,
                     float speedMin, float speedMax, float life, float size,
                     float r, float g, float b, float gravity);
static float fx_noise(const Boss& boss, float salt);

// ---------------------------------------------------------------------------
// Tuning
// ---------------------------------------------------------------------------

// THE PRINTER (level 1)
static const float PRINTER_CORE_SCREEN_Y = 64.0f;
static const float PRINTER_EXPOSE_TIME = 8.0f;
static const float PRINTER_RELOAD_TIME = 2.2f;
static const float PRINTER_WINDOW_CAP = 55.0f;
static const int PRINTER_MAX_HEALTH = 110;

// THE EMBOSSER (level 2)
static const float EMBOSS_PRESS_W = 176.0f;
static const float EMBOSS_PRESS_H = 84.0f;
static const float EMBOSS_AIM_TIME = 1.25f;
static const float EMBOSS_LOCK_TIME = 0.65f;
static const float EMBOSS_SLAM_TIME = 0.22f;
static const float EMBOSS_HOLD_TIME = 0.9f;
static const float EMBOSS_RETRACT_TIME = 0.55f;
static const float EMBOSS_COOL_TIME = 3.0f;
static const float EMBOSS_EXPOSE_TIME = EMBOSS_HOLD_TIME + EMBOSS_RETRACT_TIME + EMBOSS_COOL_TIME;
static const float EMBOSS_WINDOW_CAP = 55.0f;
static const int EMBOSS_MAX_HEALTH = 150;
static const int EMBOSS_CONTACT_DAMAGE = 22;

// INK HYDRA (level 3)
static const float HYDRA_BARRAGE_TIME = 5.2f;
static const float HYDRA_VENT_TIME = 5.0f;
static const float HYDRA_WINDOW_CAP = 60.0f;
static const int HYDRA_MAX_HEALTH = 165;
static const float HYDRA_HEAD_OFFSETS[3] = { -84.0f, 0.0f, 84.0f };

// THE SHREDDER (level 4)
static const float SHRED_SWEEP_TIME = 5.6f;
static const float SHRED_OVERHEAT_TIME = 5.4f;
static const float SHRED_WINDOW_CAP = 60.0f;
static const int SHRED_MAX_HEALTH = 195;
static const float SHRED_BLADE_OFFSET = 96.0f;
static const float SHRED_BLADE_RADIUS = 42.0f;
static const float SHRED_LOCK_START = 1.9f;
static const float SHRED_BEAM_START = 2.55f;
static const float SHRED_UNLOCK_TIME = 3.85f;
static const float SHRED_BEAM_CHARGE_TIME = SHRED_BEAM_START - SHRED_LOCK_START;
static const int SHRED_BEAM_DAMAGE = 18;
static const int SHRED_BLADE_DAMAGE = 18;


// VOID LEVIATHAN (level 5) - THE LASER POINTER
static const float POINTER_TELEGRAPH = 0.9f;
static const float POINTER_FIRE = 0.34f;
static const float POINTER_1_START = 1.15f;
static const float POINTER_2_START = 3.3f;
static const int POINTER_LASER_DAMAGE = 20;
static const int POINTER_LASER_SAMPLES = 7;

static const float LEVI_HUNT_TIME = 5.2f;
static const float LEVI_EXPOSE_TIME = 5.6f;
static const float LEVI_WINDOW_CAP = 60.0f;
static const int LEVI_MAX_HEALTH = 225;
static const int LEVI_CONTACT_DAMAGE = 22;

// VOID ANGLER (level 6) - THE MORTAR POD
static const float ANGLER_HUNT_TIME = 4.8f;
static const float ANGLER_LURE_TIME = 5.2f;
static const float ANGLER_WINDOW_CAP = 60.0f;
static const int ANGLER_MAX_HEALTH = 245;
static const int ANGLER_BITE_DAMAGE = 24;
static const int ANGLER_GRENADE_DAMAGE = 16;

// NEBULA JELLY (level 7) - THE BORG CUBE
static const float JELLY_DRIFT_TIME = 5.4f;
static const float JELLY_EXPOSE_TIME = 5.6f;
static const float JELLY_WINDOW_CAP = 60.0f;
static const int JELLY_MAX_HEALTH = 270;
static const int JELLY_TENTACLE_DAMAGE = 18;
static const float GRENADE_GRAVITY = 640.0f;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

static void begin_window(Boss& boss, float duration, float cap) {
    boss.weakPointExposed = true;
    boss.exposureDuration = duration;
    boss.exposureTimer = duration;
    boss.phaseDamageDealt = 0.0f;
    boss.phaseDamageCap = cap;
    boss.hitFlashTimer = 0.0f;
    float ar = 1.0f, ag = 0.8f, ab = 0.4f;
    boss_accent_color(boss.type, &ar, &ag, &ab);
    burst_fx(boss, boss.x, boss.y, 10, 0.0f, TAU_F, 80.0f, 220.0f, 0.35f, 3.0f, ar, ag, ab, 80.0f);
    burst_fx(boss, boss.x, boss.y, 4, 0.0f, TAU_F, 60.0f, 160.0f, 0.25f, 3.0f, 1.0f, 1.0f, 1.0f, 0.0f);
}

static void end_window(Boss& boss) {
    boss.weakPointExposed = false;
    boss.exposureTimer = 0.0f;
    boss.hitFlashTimer = 0.0f;
    float ar = 1.0f, ag = 0.8f, ab = 0.4f;
    boss_accent_color(boss.type, &ar, &ag, &ab);
    burst_fx(boss, boss.x, boss.y, 6, 0.0f, TAU_F, 30.0f, 100.0f, 0.35f, 3.0f, ar, ag, ab, -30.0f);
}

static bool window_done(const Boss& boss) {
    return !boss.weakPointExposed || boss.exposureTimer <= 0.0f ||
           boss.phaseDamageDealt >= boss.phaseDamageCap;
}

static void set_hazard(Boss& boss, int index, float x, float y, float width, float height,
                       int damage) {
    if (index < 0 || index >= MAX_BOSS_HAZARDS) return;
    BossHazard& h = boss.hazards[index];
    h.active = true;
    h.x = x;
    h.y = y;
    h.width = width;
    h.height = height;
    h.damage = damage;
}

static BossShot* spawn_shot(Boss& boss, BossShotType type, float x, float y,
                            float vx, float vy, float radius, int damage,
                            float r, float g, float b, float gravity, float lifetime,
                            float spinSpeed) {
    for (int i = 0; i < MAX_BOSS_SHOTS; i++) {
        BossShot& shot = boss.shots[i];
        if (shot.active) continue;
        shot = {};
        shot.active = true;
        shot.type = type;
        shot.x = x;
        shot.y = y;
        shot.velocityX = vx;
        shot.velocityY = vy;
        shot.radius = radius;
        shot.gravity = gravity;
        shot.lifetime = lifetime;
        shot.spin = 0.0f;
        shot.spinSpeed = spinSpeed;
        shot.damage = damage;
        shot.r = r;
        shot.g = g;
        shot.b = b;
        return &shot;
    }
    return nullptr;
}

static void fire_aimed_fan(Boss& boss, float ox, float oy, float targetX, float targetY,
                           int count, float spread, float speed, float radius, int damage,
                           float r, float g, float b) {
    float dx = targetX - ox;
    float dy = targetY - oy;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float base = std::atan2(dy, dx);
    for (int i = 0; i < count; i++) {
        float off = ((float)i - (float)(count - 1) * 0.5f) * spread;
        float a = base + off;
        spawn_shot(boss, BossShotType::InkOrb, ox, oy,
                   std::cos(a) * speed, std::sin(a) * speed,
                   radius, damage, r, g, b, 0.0f, 5.0f, 0.0f);
    }
}

static void fire_aimed_saw(Boss& boss, float ox, float oy, float targetX, float targetY,
                           float speed, float radius, int damage) {
    float dx = targetX - ox;
    float dy = targetY - oy;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float a = std::atan2(dy, dx);
    BossShot* shot = spawn_shot(boss, BossShotType::SawBlade, ox, oy,
                                std::cos(a) * speed, std::sin(a) * speed,
                                radius, damage, 0.80f, 0.86f, 0.97f, 0.0f, 5.0f, 13.0f);
    if (shot) shot->spin = (float)(boss.burstIndex & 3) * 0.6f;
}

// Lobs a grenade along a ballistic arc so it lands near (targetX, targetY).
static BossShot* fire_lob(Boss& boss, float ox, float oy, float targetX, float targetY,
                          int damage, float r, float g, float b) {
    float dx = targetX - ox;
    float dy = targetY - oy;
    float flight = clampf(0.95f + std::fabs(dx) / 820.0f, 0.9f, 1.55f);
    float vx = dx / flight;
    float vy = (dy - 0.5f * GRENADE_GRAVITY * flight * flight) / flight;
    return spawn_shot(boss, BossShotType::Grenade, ox, oy, vx, vy, 9.0f, damage,
                      r, g, b, GRENADE_GRAVITY, 3.2f, 0.0f);
}

// ---------------------------------------------------------------------------
// Pixel particle effects (sparks / embers / smoke / ink drips)
// ---------------------------------------------------------------------------

static void spawn_fx(Boss& boss, float x, float y, float velocityX, float velocityY,
                     float life, float size, float r, float g, float b, float gravity) {
    BossFxParticle& p = boss.fx[boss.fxCursor];
    boss.fxCursor = (boss.fxCursor + 1) % MAX_BOSS_FX;
    p.x = x;
    p.y = y;
    p.velocityX = velocityX;
    p.velocityY = velocityY;
    p.life = life;
    p.maxLife = life;
    p.size = size;
    p.gravity = gravity;
    p.r = r;
    p.g = g;
    p.b = b;
}

static void burst_fx(Boss& boss, float x, float y, int count, float baseAngle, float cone,
                     float speedMin, float speedMax, float life, float size,
                     float r, float g, float b, float gravity) {
    for (int i = 0; i < count; i++) {
        float h1 = std::sin((float)i * 12.9898f + x * 0.137f + y * 0.071f + boss.age * 7.1f) * 43758.5453f;
        h1 -= std::floor(h1);
        float h2 = std::sin((float)i * 78.233f + x * 0.053f + y * 0.191f + boss.age * 3.7f) * 24634.6345f;
        h2 -= std::floor(h2);
        float angle;
        if (count == 1) {
            angle = baseAngle + (h1 - 0.5f) * cone;
        } else {
            angle = baseAngle - cone * 0.5f + cone * ((float)i + 0.5f) / (float)count;
            angle += (h1 - 0.5f) * cone / (float)count;
        }
        float speed = speedMin + (speedMax - speedMin) * h2;
        float jitterLife = life * (0.7f + 0.4f * h1);
        spawn_fx(boss, x, y, std::cos(angle) * speed, std::sin(angle) * speed,
                 jitterLife, size, r, g, b, gravity);
    }
}

static float fx_noise(const Boss& boss, float salt) {
    float h = std::sin((float)boss.fxCursor * 12.9898f + boss.age * 41.3f + salt * 17.7f) * 43758.5453f;
    return h - std::floor(h);
}

static void update_fx(Boss& boss, float dt) {
    if (boss.fxTimer > 0.0f) {
        boss.fxTimer -= dt;
        if (boss.fxTimer < 0.0f) boss.fxTimer = 0.0f;
    }
    for (int i = 0; i < MAX_BOSS_FX; i++) {
        BossFxParticle& p = boss.fx[i];
        if (p.life <= 0.0f) continue;
        p.velocityY += p.gravity * dt;
        p.x += p.velocityX * dt;
        p.y += p.velocityY * dt;
        p.life -= dt;
        if (p.life < 0.0f) p.life = 0.0f;
    }
}

static void clear_fx(Boss& boss) {
    for (int i = 0; i < MAX_BOSS_FX; i++) {
        boss.fx[i].life = 0.0f;
        boss.fx[i].maxLife = 0.0f;
    }
    boss.fxCursor = 0;
    boss.fxTimer = 0.0f;
}

static void update_shots(Boss& boss, float dt) {
    for (int i = 0; i < MAX_BOSS_SHOTS; i++) {
        BossShot& shot = boss.shots[i];
        if (!shot.active) continue;
        shot.velocityY += shot.gravity * dt;
        shot.x += shot.velocityX * dt;
        shot.y += shot.velocityY * dt;
        shot.spin += shot.spinSpeed * dt;
        shot.lifetime -= dt;
        if (shot.lifetime <= 0.0f) {
            if (shot.type == BossShotType::Grenade) {
                burst_fx(boss, shot.x, shot.y, 10, 0.0f, TAU_F, 50.0f, 170.0f, 0.4f, 4.0f,
                         0.95f, 0.65f, 0.30f, 260.0f);
                burst_fx(boss, shot.x, shot.y, 6, 0.0f, TAU_F, 30.0f, 90.0f, 0.55f, 5.0f,
                         0.55f, 0.55f, 0.62f, -20.0f);
            } else {
                burst_fx(boss, shot.x, shot.y, 5, 0.0f, TAU_F, 30.0f, 110.0f, 0.25f, 3.0f,
                         shot.r, shot.g, shot.b, 60.0f);
            }
            shot.active = false;
        } else if (shot.y > boss.cameraTopY + 1100.0f || shot.y < boss.cameraTopY - 220.0f ||
                   shot.x < -90.0f || shot.x > boss.shaftWidth + 90.0f) {
            shot.active = false;
        }
    }
}

// ---------------------------------------------------------------------------
// Roster / configuration
// ---------------------------------------------------------------------------

BossType boss_type_for_level(int level) {
    int index = (level - 1) % BOSS_COUNT;
    if (index < 0) index = 0;
    return (BossType)index;
}

const char* boss_name(BossType type) {
    switch (type) {
        case BossType::PrinterCore: return "THE PRINTER";
        case BossType::Embosser:    return "THE EMBOSSER";
        case BossType::InkHydra:    return "INK HYDRA";
        case BossType::Shredder:    return "THE SHREDDER";
        case BossType::VoidLeviathan: return "THE LASER POINTER";
        case BossType::VoidAngler:  return "THE MORTAR POD";
        case BossType::NebulaJelly: return "THE BORG CUBE";
        default:                    return "BOSS";
    }
}

void boss_accent_color(BossType type, float* r, float* g, float* b) {
    float cr = 1.0f, cg = 0.45f, cb = 0.35f;
    switch (type) {
        case BossType::PrinterCore: cr = 1.0f;  cg = 0.45f; cb = 0.35f; break;
        case BossType::Embosser:    cr = 1.0f;  cg = 0.72f; cb = 0.30f; break;
        case BossType::InkHydra:    cr = 1.0f;  cg = 0.38f; cb = 0.85f; break;
        case BossType::Shredder:    cr = 0.80f; cg = 0.86f; cb = 1.0f;  break;
        case BossType::VoidLeviathan: cr = 1.0f;  cg = 0.38f; cb = 0.28f; break;
        case BossType::VoidAngler:  cr = 1.0f;  cg = 0.62f; cb = 0.26f; break;
        case BossType::NebulaJelly: cr = 0.42f; cg = 1.0f;  cb = 0.55f; break;
        default: break;
    }
    if (r) *r = cr;
    if (g) *g = cg;
    if (b) *b = cb;
}

const char* boss_hint(const Boss& boss) {
    if (boss.weakPointExposed) {
        switch (boss.type) {
            case BossType::PrinterCore: return "SHOOT THE CORE!";
            case BossType::Embosser:    return "SMASH THE HOT DIE!";
            case BossType::InkHydra:    return "BLAST THE INK HEART!";
            case BossType::Shredder:    return "HIT THE MOTOR CORE!";
            case BossType::VoidLeviathan: return "BLAST THE LASER CORE!";
            case BossType::VoidAngler:  return "BLAST THE POD CORE!";
            case BossType::NebulaJelly: return "BURN THE CUBE CORE!";
            default: break;
        }
    }
    switch (boss.type) {
        case BossType::PrinterCore: return "RELOADING PRINTER...";
        case BossType::Embosser:    return "DODGE THE PRESS!";
        case BossType::InkHydra:    return "DODGE THE INK BARRAGE!";
        case BossType::Shredder:    return "DODGE THE SAW BLADES!";
        case BossType::VoidLeviathan: return "DODGE THE LASER POINTER!";
        case BossType::VoidAngler:  return "DODGE THE MORTAR SHELLS!";
        case BossType::NebulaJelly: return "DODGE THE SOLDER CYBORGS!";
        default: break;
    }
    return "";
}

Boss boss_create(BossType type, int level) {
    Boss boss = {};
    boss.type = type;
    boss.level = level;
    boss.state = BossState::Dormant;
    switch (type) {
        case BossType::PrinterCore:
            boss.maxHealth = PRINTER_MAX_HEALTH;
            boss.width = 56.0f;
            boss.height = 40.0f;
            break;
        case BossType::Embosser:
            boss.maxHealth = EMBOSS_MAX_HEALTH;
            boss.width = 112.0f;
            boss.height = 30.0f;
            break;
        case BossType::InkHydra:
            boss.maxHealth = HYDRA_MAX_HEALTH;
            boss.width = 70.0f;
            boss.height = 54.0f;
            break;
        case BossType::Shredder:
            boss.maxHealth = SHRED_MAX_HEALTH;
            boss.width = 66.0f;
            boss.height = 52.0f;
            break;
        case BossType::VoidLeviathan:
            boss.maxHealth = LEVI_MAX_HEALTH;
            boss.width = 58.0f;
            boss.height = 52.0f;
            break;
        case BossType::VoidAngler:
            boss.maxHealth = ANGLER_MAX_HEALTH;
            boss.width = 48.0f;
            boss.height = 48.0f;
            break;
        case BossType::NebulaJelly:
            boss.maxHealth = JELLY_MAX_HEALTH;
            boss.width = 50.0f;
            boss.height = 42.0f;
            break;
        default:
            boss.maxHealth = 100;
            boss.width = 50.0f;
            boss.height = 40.0f;
            break;
    }
    boss.health = boss.maxHealth;
    return boss;
}

void boss_clear_attacks(Boss& boss) {
    for (int i = 0; i < MAX_BOSS_SHOTS; i++) boss.shots[i].active = false;
    for (int i = 0; i < MAX_BOSS_HAZARDS; i++) boss.hazards[i].active = false;
    boss.beamCharge = 0.0f;
    boss.beamActive = 0.0f;
}

void boss_begin_fight(Boss& boss) {
    boss.stateTimer = 0.0f;
    boss.age = 0.0f;
    boss.hitFlashTimer = 0.0f;
    boss.weakPointExposed = false;
    boss.exposureTimer = 0.0f;
    boss.exposureDuration = 0.0f;
    boss.phaseDamageDealt = 0.0f;
    boss.burstIndex = 0;
    boss.fireTimer = 0.8f;
    boss.secondaryTimer = 2.0f;
    boss.impactTimer = 0.0f;
    boss.movePhase = 0.0f;
    boss.moveX = 360.0f;
    boss.spinAngle = 0.0f;
    for (int i = 0; i < 3; i++) boss.headRecoil[i] = 0.0f;
    clear_fx(boss);
    boss_clear_attacks(boss);

    switch (boss.type) {
        case BossType::PrinterCore:
            boss.state = BossState::CoreExposed;
            boss.stateDuration = PRINTER_EXPOSE_TIME;
            begin_window(boss, PRINTER_EXPOSE_TIME, PRINTER_WINDOW_CAP);
            boss.fireTimer = 0.9f;
            break;
        case BossType::Embosser:
            boss.state = BossState::EmbossAim;
            boss.stateDuration = EMBOSS_AIM_TIME;
            boss.pressX = 360.0f;
            boss.pressY = 0.0f;
            boss.pressTargetX = boss.pressX;
            boss.pressTargetY = 0.0f;
            boss.fireTimer = 0.8f;
            break;
        case BossType::InkHydra:
            boss.state = BossState::HydraBarrage;
            boss.stateDuration = HYDRA_BARRAGE_TIME;
            boss.fireTimer = 0.4f;
            boss.secondaryTimer = 2.0f;
            break;
        case BossType::Shredder:
            boss.state = BossState::ShredderSweep;
            boss.stateDuration = SHRED_SWEEP_TIME;
            boss.fireTimer = 0.7f;
            break;
        case BossType::VoidLeviathan:
            boss.state = BossState::LeviathanHunt;
            boss.stateDuration = LEVI_HUNT_TIME;
            boss.moveX = 360.0f;
            boss.fireTimer = 0.6f;
            boss.secondaryTimer = 1.6f;
            break;
        case BossType::VoidAngler:
            boss.state = BossState::AnglerHunt;
            boss.stateDuration = ANGLER_HUNT_TIME;
            boss.moveX = 360.0f;
            boss.beamActive = 1.0f;
            boss.fireTimer = 0.8f;
            break;
        case BossType::NebulaJelly:
            boss.state = BossState::JellyDrift;
            boss.stateDuration = JELLY_DRIFT_TIME;
            boss.moveX = 360.0f;
            boss.fireTimer = 1.2f;
            boss.secondaryTimer = 1.0f;
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Per-boss update
// ---------------------------------------------------------------------------

static void update_printer(Boss& boss, float dt, float cameraTopY, float playerX,
                           float playerY, float printerX) {
    boss.moveX = printerX;
    boss.x = printerX;
    boss.y = cameraTopY + PRINTER_CORE_SCREEN_Y;
    boss.bodyCenterX = printerX;
    boss.bodyCenterY = boss.y;
    boss.bodyWidth = 48.0f;
    boss.bodyHeight = 48.0f;

    boss.fireTimer -= dt;
    if (boss.fireTimer <= 0.0f) {
        boss.fireTimer = (boss.state == BossState::CoreExposed) ? 1.45f : 1.8f;
        fire_aimed_fan(boss, boss.x, boss.y + 12.0f, playerX, playerY, 3, 0.22f, 235.0f,
                       7.0f, 6, 0.95f, 0.32f, 0.90f);
        burst_fx(boss, boss.x, boss.y + 14.0f, 7, PI_F * 0.5f, 2.0f, 70.0f, 200.0f, 0.28f, 3.0f,
                 0.95f, 0.32f, 0.90f, 90.0f);
        burst_fx(boss, boss.x, boss.y + 14.0f, 3, PI_F * 0.5f, 1.4f, 60.0f, 150.0f, 0.2f, 3.0f,
                 1.0f, 1.0f, 0.85f, 0.0f);
        boss.burstIndex++;
    }

    // Pixel ambience: embers while exposed, coolant steam while reloading.
    boss.fxTimer -= dt;
    if (boss.fxTimer <= 0.0f) {
        if (boss.state == BossState::CoreExposed) {
            boss.fxTimer = 0.07f;
            float a = fx_noise(boss, 1.0f) * TAU_F;
            float rad = 24.0f + fx_noise(boss, 2.0f) * 12.0f;
            spawn_fx(boss, boss.x + std::cos(a) * rad, boss.y + std::sin(a) * rad * 0.7f,
                     -std::cos(a) * 30.0f, -40.0f - fx_noise(boss, 3.0f) * 70.0f,
                     0.5f, 3.0f, 1.0f, 0.55f + 0.25f * fx_noise(boss, 4.0f), 0.85f, -30.0f);
        } else {
            boss.fxTimer = 0.09f;
            float side = (fx_noise(boss, 5.0f) < 0.5f) ? -1.0f : 1.0f;
            spawn_fx(boss, boss.x + side * (14.0f + fx_noise(boss, 6.0f) * 10.0f),
                     boss.y + 10.0f + fx_noise(boss, 7.0f) * 8.0f,
                     side * 18.0f, -30.0f - fx_noise(boss, 8.0f) * 40.0f,
                     0.55f, 4.0f, 0.66f, 0.72f, 0.82f, -25.0f);
        }
    }

    if (boss.state == BossState::CoreExposed) {
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::CoreReloading;
            boss.stateTimer = 0.0f;
            boss.stateDuration = PRINTER_RELOAD_TIME;
            boss.fireTimer = 1.0f;
        }
    } else if (boss.state == BossState::CoreReloading) {
        if (boss.stateTimer >= PRINTER_RELOAD_TIME) {
            boss.state = BossState::CoreExposed;
            boss.stateTimer = 0.0f;
            boss.stateDuration = PRINTER_EXPOSE_TIME;
            begin_window(boss, PRINTER_EXPOSE_TIME, PRINTER_WINDOW_CAP);
            boss.fireTimer = 0.8f;
        }
    }
}

static void update_embosser(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                            float playerX, float playerY) {
    float halfW = EMBOSS_PRESS_W * 0.5f;
    boss.pressRestY = cameraTopY + 128.0f;
    if (boss.impactTimer > 0.0f) {
        boss.impactTimer -= dt;
        if (boss.impactTimer < 0.0f) boss.impactTimer = 0.0f;
    }

    switch (boss.state) {
        case BossState::EmbossAim: {
            if (boss.stateTimer <= dt) boss.pressY = boss.pressRestY;
            float aimK = 1.0f - std::exp(-10.0f * dt);
            if (boss.stateTimer < EMBOSS_LOCK_TIME) {
                // Still tracking: the red target column follows the player.
                boss.pressTargetX = clampf(playerX, halfW + 8.0f, shaftWidth - halfW - 8.0f);
                float targetBottom = clampf(playerY + 46.0f, cameraTopY + 320.0f, cameraTopY + 640.0f);
                boss.pressTargetY = targetBottom - EMBOSS_PRESS_H * 0.5f;
            } else {
                // Locked on: the target stays put so the player can escape.
                aimK = 1.0f - std::exp(-14.0f * dt);
            }
            boss.pressX += (boss.pressTargetX - boss.pressX) * aimK;
            boss.pressY += (boss.pressRestY - boss.pressY) * (1.0f - std::exp(-10.0f * dt));
            // Hydraulic vent puffs while lining up the slam.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.14f;
                float side = (fx_noise(boss, 1.0f) < 0.5f) ? -1.0f : 1.0f;
                spawn_fx(boss, boss.pressX + side * (58.0f + fx_noise(boss, 2.0f) * 12.0f),
                         boss.pressY + 16.0f + fx_noise(boss, 3.0f) * 12.0f,
                         side * 22.0f, -26.0f - fx_noise(boss, 4.0f) * 36.0f,
                         0.5f, 4.0f, 0.68f, 0.73f, 0.82f, -30.0f);
            }
            if (boss.stateTimer >= EMBOSS_AIM_TIME) {
                boss.pressFromX = boss.pressX;
                boss.pressFromY = boss.pressY;
                boss.state = BossState::EmbossSlam;
                boss.stateTimer = 0.0f;
                boss.stateDuration = EMBOSS_SLAM_TIME;
                burst_fx(boss, boss.pressX, boss.pressY + EMBOSS_PRESS_H * 0.5f, 8,
                         PI_F * 0.5f, 2.2f, 80.0f, 220.0f, 0.3f, 3.0f, 1.0f, 0.62f, 0.22f, 260.0f);
            }
            break;
        }
        case BossState::EmbossSlam: {
            float u = clampf(boss.stateTimer / EMBOSS_SLAM_TIME, 0.0f, 1.0f);
            float e = u * u;
            boss.pressX = boss.pressFromX + (boss.pressTargetX - boss.pressFromX) * u;
            boss.pressY = boss.pressFromY + (boss.pressTargetY - boss.pressFromY) * e;
            set_hazard(boss, 0, boss.pressX - halfW, boss.pressY - EMBOSS_PRESS_H * 0.5f,
                       EMBOSS_PRESS_W, EMBOSS_PRESS_H, EMBOSS_CONTACT_DAMAGE);
            if (u >= 1.0f) {
                boss.pressX = boss.pressTargetX;
                boss.pressY = boss.pressTargetY;
                boss.impactTimer = 0.35f;
                // Pixel impact burst: sparks, smoke and a hot white flash ring.
                float hitY = boss.pressY + EMBOSS_PRESS_H * 0.5f;
                burst_fx(boss, boss.pressX, hitY, 18, -PI_F * 0.5f, PI_F * 1.7f, 120.0f, 380.0f,
                         0.45f, 4.0f, 1.0f, 0.74f, 0.26f, 540.0f);
                burst_fx(boss, boss.pressX, hitY, 10, -PI_F * 0.5f, PI_F * 1.2f, 30.0f, 110.0f,
                         0.6f, 5.0f, 0.6f, 0.58f, 0.64f, -30.0f);
                burst_fx(boss, boss.pressX, hitY, 6, -PI_F * 0.5f, PI_F * 1.4f, 160.0f, 320.0f,
                         0.24f, 4.0f, 1.0f, 0.96f, 0.8f, 200.0f);
                // Molten splashes arc out sideways from the impact corners.
                float by = boss.pressY + EMBOSS_PRESS_H * 0.5f - 10.0f;
                for (int side = -1; side <= 1; side += 2) {
                    for (int k = 0; k < 2; k++) {
                        spawn_shot(boss, BossShotType::InkOrb,
                                   boss.pressX + (float)side * (halfW - 20.0f), by,
                                   (float)side * (150.0f + 80.0f * (float)k),
                                   -150.0f - 60.0f * (float)k,
                                   7.5f, 7, 1.0f, 0.60f, 0.18f, 520.0f, 3.0f, 0.0f);
                    }
                }
                boss.state = BossState::EmbossHold;
                boss.stateTimer = 0.0f;
                boss.stateDuration = EMBOSS_HOLD_TIME;
                begin_window(boss, EMBOSS_EXPOSE_TIME, EMBOSS_WINDOW_CAP);
                boss.fireTimer = 0.9f;
            }
            break;
        }
        case BossState::EmbossHold: {
            boss.pressX = boss.pressTargetX;
            boss.pressY = boss.pressTargetY;
            set_hazard(boss, 0, boss.pressX - halfW, boss.pressY - EMBOSS_PRESS_H * 0.5f,
                       EMBOSS_PRESS_W, EMBOSS_PRESS_H, EMBOSS_CONTACT_DAMAGE);
            // Embers lift off the red-hot die plate.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.06f;
                float ex = boss.pressX - 56.0f + fx_noise(boss, 1.0f) * 112.0f;
                spawn_fx(boss, ex, boss.pressY + EMBOSS_PRESS_H * 0.5f - 12.0f,
                         (fx_noise(boss, 2.0f) - 0.5f) * 40.0f, -50.0f - fx_noise(boss, 3.0f) * 80.0f,
                         0.55f, 3.0f, 1.0f, 0.62f + 0.3f * fx_noise(boss, 4.0f), 0.24f, -50.0f);
            }
            if (boss.stateTimer >= EMBOSS_HOLD_TIME) {
                if (window_done(boss)) {
                    end_window(boss);
                    boss.state = BossState::EmbossAim;
                    boss.stateTimer = 0.0f;
                    boss.stateDuration = EMBOSS_AIM_TIME;
                    boss.fireTimer = 0.8f;
                } else {
                    boss.pressFromY = boss.pressY;
                    boss.state = BossState::EmbossRetract;
                    boss.stateTimer = 0.0f;
                    boss.stateDuration = EMBOSS_RETRACT_TIME;
                }
            }
            break;
        }
        case BossState::EmbossRetract: {
            float u = clampf(boss.stateTimer / EMBOSS_RETRACT_TIME, 0.0f, 1.0f);
            float e = u * (2.0f - u);
            boss.pressY = boss.pressFromY + (boss.pressRestY - boss.pressFromY) * e;
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.05f;
                float ex = boss.pressX - 56.0f + fx_noise(boss, 1.0f) * 112.0f;
                spawn_fx(boss, ex, boss.pressY + EMBOSS_PRESS_H * 0.5f - 8.0f,
                         (fx_noise(boss, 2.0f) - 0.5f) * 50.0f, 30.0f + fx_noise(boss, 3.0f) * 60.0f,
                         0.3f, 3.0f, 0.72f, 0.76f, 0.84f, 180.0f);
            }
            if (u >= 1.0f) {
                boss.pressY = boss.pressRestY;
                if (window_done(boss)) {
                    end_window(boss);
                    boss.state = BossState::EmbossAim;
                    boss.stateTimer = 0.0f;
                    boss.stateDuration = EMBOSS_AIM_TIME;
                    boss.fireTimer = 0.8f;
                } else {
                    boss.state = BossState::EmbossCool;
                    boss.stateTimer = 0.0f;
                    boss.stateDuration = EMBOSS_COOL_TIME;
                    boss.fireTimer = 0.9f;
                }
            }
            break;
        }
        case BossState::EmbossCool: {
            float targetX = clampf(playerX, halfW + 8.0f, shaftWidth - halfW - 8.0f);
            float k = 1.0f - std::exp(-1.6f * dt);
            boss.pressX += (targetX - boss.pressX) * k;
            boss.pressY += (boss.pressRestY - boss.pressY) * k;
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.08f;
                float side = (fx_noise(boss, 1.0f) < 0.5f) ? -1.0f : 1.0f;
                spawn_fx(boss, boss.pressX + side * (30.0f + fx_noise(boss, 2.0f) * 40.0f),
                         boss.pressY + EMBOSS_PRESS_H * 0.5f - 10.0f,
                         (fx_noise(boss, 3.0f) - 0.5f) * 30.0f, -40.0f - fx_noise(boss, 4.0f) * 50.0f,
                         0.65f, 5.0f, 0.62f, 0.66f, 0.75f, -25.0f);
            }
            boss.fireTimer -= dt;
            if (boss.fireTimer <= 0.0f) {
                boss.fireTimer = 0.95f;
                float side = ((boss.burstIndex % 2) == 0) ? -1.0f : 1.0f;
                float ox = boss.pressX + side * 52.0f;
                float oy = boss.pressY + EMBOSS_PRESS_H * 0.5f;
                fire_aimed_fan(boss, ox, oy, playerX, playerY, 1, 0.0f, 230.0f, 7.5f, 7,
                               1.0f, 0.55f, 0.18f);
                burst_fx(boss, ox, oy, 5, PI_F * 0.5f, 1.8f, 60.0f, 180.0f, 0.25f, 3.0f,
                         1.0f, 0.56f, 0.2f, 120.0f);
                boss.burstIndex++;
            }
            if (window_done(boss)) {
                end_window(boss);
                boss.state = BossState::EmbossAim;
                boss.stateTimer = 0.0f;
                boss.stateDuration = EMBOSS_AIM_TIME;
                boss.fireTimer = 0.8f;
            }
            break;
        }
        default:
            break;
    }

    boss.x = boss.pressX;
    boss.y = boss.pressY + EMBOSS_PRESS_H * 0.5f - 8.0f;
    boss.bodyCenterX = boss.pressX;
    boss.bodyCenterY = boss.pressY;
    boss.bodyWidth = EMBOSS_PRESS_W;
    boss.bodyHeight = EMBOSS_PRESS_H;
}

static void update_hydra(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                         float playerX, float playerY) {
    boss.movePhase += dt;
    float barY = cameraTopY + 86.0f;
    float amp = (boss.state == BossState::HydraVent) ? 70.0f : 150.0f;
    float manifoldX = shaftWidth * 0.5f + std::sin(boss.movePhase * 0.62f) * amp;
    manifoldX = clampf(manifoldX, 120.0f, shaftWidth - 120.0f);
    boss.moveX = manifoldX;

    for (int i = 0; i < 3; i++) {
        float phase = boss.movePhase * 2.1f + (float)i * 2.0f;
        boss.headX[i] = manifoldX + HYDRA_HEAD_OFFSETS[i] + std::sin(phase) * 18.0f;
        boss.headY[i] = barY + 58.0f + std::cos(phase) * 10.0f - boss.headRecoil[i] * 12.0f;
        if (boss.headRecoil[i] > 0.0f) {
            boss.headRecoil[i] -= dt * 4.5f;
            if (boss.headRecoil[i] < 0.0f) boss.headRecoil[i] = 0.0f;
        }
    }

    boss.x = manifoldX;
    boss.y = cameraTopY + 176.0f;
    boss.bodyCenterX = manifoldX;
    boss.bodyCenterY = cameraTopY + 122.0f;
    boss.bodyWidth = 220.0f;
    boss.bodyHeight = 120.0f;

    if (boss.state == BossState::HydraBarrage) {
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 0.42f;
            int head = boss.burstIndex % 3;
            fire_aimed_fan(boss, boss.headX[head], boss.headY[head] + 18.0f, playerX, playerY,
                           3, 0.22f, 250.0f, 6.5f, 6, 1.0f, 0.36f, 0.84f);
            burst_fx(boss, boss.headX[head], boss.headY[head] + 27.0f, 7, PI_F * 0.5f, 1.7f,
                     90.0f, 260.0f, 0.3f, 3.0f, 1.0f, 0.36f, 0.84f, 110.0f);
            burst_fx(boss, boss.headX[head], boss.headY[head] + 27.0f, 3, PI_F * 0.5f, 1.2f,
                     70.0f, 190.0f, 0.2f, 3.0f, 1.0f, 1.0f, 0.9f, 0.0f);
            boss.headRecoil[head] = 1.0f;
            boss.burstIndex++;
        }
        boss.secondaryTimer -= dt;
        if (boss.secondaryTimer <= 0.0f) {
            boss.secondaryTimer = 3.0f;
            float cx = manifoldX;
            float cy = cameraTopY + 130.0f;
            const int RING = 10;
            float base = boss.age * 0.7f;
            for (int k = 0; k < RING; k++) {
                float a = base + (float)k * TAU_F / (float)RING;
                spawn_shot(boss, BossShotType::InkOrb, cx, cy,
                           std::cos(a) * 185.0f, std::sin(a) * 185.0f,
                           7.0f, 6, 0.35f, 0.85f, 1.0f, 0.0f, 4.5f, 0.0f);
            }
            burst_fx(boss, cx, cy, 12, 0.0f, TAU_F, 110.0f, 260.0f, 0.36f, 3.0f,
                     0.35f, 0.85f, 1.0f, 60.0f);
            burst_fx(boss, cx, cy, 5, 0.0f, TAU_F, 80.0f, 180.0f, 0.25f, 3.0f,
                     1.0f, 1.0f, 0.95f, 0.0f);
            for (int i = 0; i < 3; i++) boss.headRecoil[i] = 0.7f;
        }
        if (boss.stateTimer >= HYDRA_BARRAGE_TIME) {
            boss.state = BossState::HydraVent;
            boss.stateTimer = 0.0f;
            boss.stateDuration = HYDRA_VENT_TIME;
            begin_window(boss, HYDRA_VENT_TIME, HYDRA_WINDOW_CAP);
            boss.fireTimer = 1.1f;
            burst_fx(boss, manifoldX, cameraTopY + 130.0f, 14, 0.0f, TAU_F, 90.0f, 250.0f, 0.4f, 3.0f,
                     0.4f, 0.9f, 1.0f, 40.0f);
        }
        // Ink drips falling from the manifold during the barrage.
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.11f;
            spawn_fx(boss, manifoldX - 90.0f + fx_noise(boss, 1.0f) * 180.0f, barY + 16.0f,
                     (fx_noise(boss, 2.0f) - 0.5f) * 20.0f, 20.0f + fx_noise(boss, 3.0f) * 50.0f,
                     0.9f, 2.0f, 0.62f, 0.28f, 0.72f, 260.0f);
        }
    } else if (boss.state == BossState::HydraVent) {
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 1.55f;
            int head = boss.burstIndex % 3;
            boss.burstIndex++;
            fire_aimed_fan(boss, boss.headX[head], boss.headY[head] + 18.0f, playerX, playerY,
                           1, 0.0f, 210.0f, 7.0f, 6, 1.0f, 0.36f, 0.84f);
            burst_fx(boss, boss.headX[head], boss.headY[head] + 27.0f, 5, PI_F * 0.5f, 1.6f,
                     70.0f, 190.0f, 0.28f, 3.0f, 1.0f, 0.36f, 0.84f, 90.0f);
            boss.headRecoil[head] = 1.0f;
        }
        // Pressurised pixel steam venting from all three nozzle pods.
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.06f;
            int pod = (int)(fx_noise(boss, 1.0f) * 3.0f) % 3;
            spawn_fx(boss, boss.headX[pod] + (fx_noise(boss, 2.0f) - 0.5f) * 14.0f,
                     boss.headY[pod] + 30.0f,
                     (fx_noise(boss, 3.0f) - 0.5f) * 50.0f, -40.0f - fx_noise(boss, 4.0f) * 80.0f,
                     0.75f, 4.0f, 0.82f, 0.9f, 0.98f, -25.0f);
        }
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::HydraBarrage;
            boss.stateTimer = 0.0f;
            boss.stateDuration = HYDRA_BARRAGE_TIME;
            boss.fireTimer = 0.45f;
            boss.secondaryTimer = 1.8f;
            boss.burstIndex = 0;
            burst_fx(boss, boss.x, boss.y, 8, 0.0f, TAU_F, 60.0f, 180.0f, 0.3f, 3.0f,
                     0.55f, 0.3f, 0.85f, 40.0f);
        }
    }
}

static void update_shredder(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                            float playerX, float playerY) {
    float carriageY = cameraTopY + 122.0f;
    float center = shaftWidth * 0.5f;
    bool sweeping = (boss.state == BossState::ShredderSweep);
    float t = boss.stateTimer;
    bool locked = sweeping && t >= SHRED_LOCK_START && t < SHRED_UNLOCK_TIME;

    if (!locked) {
        boss.movePhase += dt;
        if (!sweeping) {
            float target = center + std::sin(boss.movePhase * 0.8f) * 40.0f;
            boss.moveX += (target - boss.moveX) * (1.0f - std::exp(-2.6f * dt));
        } else {
            float target = center + std::sin(boss.movePhase * 1.75f) * 185.0f;
            boss.moveX += (target - boss.moveX) * (1.0f - std::exp(-7.0f * dt));
        }
    }
    if (boss.moveX < 150.0f) boss.moveX = 150.0f;
    if (boss.moveX > shaftWidth - 150.0f) boss.moveX = shaftWidth - 150.0f;

    boss.spinAngle += dt * (sweeping ? 11.0f : 4.5f);
    boss.bladeRadius = SHRED_BLADE_RADIUS;
    for (int i = 0; i < 2; i++) {
        boss.bladeX[i] = boss.moveX + (i == 0 ? -SHRED_BLADE_OFFSET : SHRED_BLADE_OFFSET);
        boss.bladeY[i] = carriageY;
        set_hazard(boss, i, boss.bladeX[i] - 30.0f, carriageY - 30.0f, 60.0f, 60.0f,
                   SHRED_BLADE_DAMAGE);
    }

    boss.x = boss.moveX;
    boss.y = carriageY;
    boss.bodyCenterX = boss.moveX;
    boss.bodyCenterY = carriageY;
    boss.bodyWidth = 280.0f;
    boss.bodyHeight = 96.0f;

    if (sweeping) {
        float prevT = t - dt;
        if (prevT < SHRED_LOCK_START && t >= SHRED_LOCK_START) {
            boss.beamX[0] = boss.bladeX[0];
            boss.beamX[1] = boss.bladeX[1];
        }
        if (t >= SHRED_LOCK_START && t < SHRED_BEAM_START) {
            boss.beamCharge = clampf((t - SHRED_LOCK_START) / SHRED_BEAM_CHARGE_TIME, 0.0f, 1.0f);
            boss.beamActive = 0.0f;
            // Charge sparks gather under both blades while the beams wind up.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.05f;
                int b = (fx_noise(boss, 1.0f) < 0.5f) ? 0 : 1;
                spawn_fx(boss, boss.beamX[b] + (fx_noise(boss, 2.0f) - 0.5f) * 20.0f,
                         carriageY + 24.0f + fx_noise(boss, 3.0f) * 26.0f,
                         (fx_noise(boss, 4.0f) - 0.5f) * 30.0f, 30.0f + fx_noise(boss, 5.0f) * 50.0f,
                         0.22f, 3.0f, 1.0f, 0.45f + 0.35f * boss.beamCharge, 0.2f, 0.0f);
            }
        } else if (t >= SHRED_BEAM_START && t < SHRED_UNLOCK_TIME) {
            if (boss.beamActive <= 0.0f) {
                for (int i = 0; i < 2; i++) {
                    burst_fx(boss, boss.beamX[i], carriageY + 22.0f, 10, PI_F * 0.5f, 0.9f,
                             160.0f, 420.0f, 0.32f, 4.0f, 1.0f, 0.62f, 0.3f, 200.0f);
                    burst_fx(boss, boss.beamX[i], carriageY + 22.0f, 4, PI_F * 0.5f, 0.6f,
                             180.0f, 380.0f, 0.2f, 3.0f, 1.0f, 0.96f, 0.8f, 0.0f);
                }
            }
            boss.beamCharge = 1.0f;
            boss.beamActive = 1.0f;
            for (int i = 0; i < 2; i++) {
                set_hazard(boss, 2 + i, boss.beamX[i] - 13.0f, carriageY + 20.0f,
                           26.0f, 1400.0f, SHRED_BEAM_DAMAGE);
            }
            // Hot pixel sparks spraying off the cutting beams.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.035f;
                int b = (fx_noise(boss, 6.0f) < 0.5f) ? 0 : 1;
                spawn_fx(boss, boss.beamX[b] + (fx_noise(boss, 1.0f) - 0.5f) * 14.0f,
                         carriageY + 40.0f + fx_noise(boss, 2.0f) * 420.0f,
                         (fx_noise(boss, 3.0f) - 0.5f) * 140.0f, 160.0f + fx_noise(boss, 4.0f) * 240.0f,
                         0.28f, 3.0f, 1.0f, 0.68f, 0.3f, 120.0f);
            }
        } else {
            boss.beamCharge = 0.0f;
            boss.beamActive = 0.0f;
        }

        if (t < SHRED_LOCK_START || t >= SHRED_UNLOCK_TIME) {
            // Friction sparks spitting off the blade teeth while sweeping.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.045f;
                int b = (fx_noise(boss, 7.0f) < 0.5f) ? 0 : 1;
                spawn_fx(boss, boss.bladeX[b] + (fx_noise(boss, 1.0f) - 0.5f) * 64.0f,
                         carriageY + 38.0f + fx_noise(boss, 2.0f) * 10.0f,
                         (fx_noise(boss, 3.0f) - 0.5f) * 180.0f, 90.0f + fx_noise(boss, 4.0f) * 180.0f,
                         0.34f, 3.0f, 1.0f, 0.72f + 0.2f * fx_noise(boss, 5.0f), 0.3f, 480.0f);
            }
            boss.fireTimer -= dt;
            if (boss.fireTimer <= 0.0f) {
                boss.fireTimer = 0.62f;
                int b = boss.burstIndex % 2;
                boss.burstIndex++;
                fire_aimed_saw(boss, boss.bladeX[b], carriageY + 20.0f, playerX, playerY,
                               235.0f, 11.0f, 9);
                burst_fx(boss, boss.bladeX[b], carriageY + 20.0f, 6, 0.0f, TAU_F, 80.0f, 210.0f,
                         0.22f, 3.0f, 0.85f, 0.9f, 1.0f, 80.0f);
                burst_fx(boss, boss.bladeX[b], carriageY + 20.0f, 3, 0.0f, TAU_F, 60.0f, 160.0f,
                         0.18f, 3.0f, 1.0f, 1.0f, 0.9f, 0.0f);
            }
        }

        if (t >= SHRED_SWEEP_TIME) {
            boss.state = BossState::ShredderOverheat;
            boss.stateTimer = 0.0f;
            boss.stateDuration = SHRED_OVERHEAT_TIME;
            begin_window(boss, SHRED_OVERHEAT_TIME, SHRED_WINDOW_CAP);
            boss.fireTimer = 0.9f;
            boss.beamCharge = 0.0f;
            boss.beamActive = 0.0f;
            burst_fx(boss, boss.moveX, carriageY, 16, 0.0f, TAU_F, 110.0f, 300.0f, 0.42f, 4.0f,
                     1.0f, 0.55f, 0.22f, 220.0f);
            burst_fx(boss, boss.moveX, carriageY, 8, 0.0f, TAU_F, 30.0f, 110.0f, 0.6f, 5.0f,
                     0.58f, 0.56f, 0.64f, -30.0f);
        }
    } else if (boss.state == BossState::ShredderOverheat) {
        // Molten embers and smoke pouring out of the exposed motor core.
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.05f;
            float ex = boss.moveX + (fx_noise(boss, 1.0f) - 0.5f) * 44.0f;
            bool smoke = fx_noise(boss, 5.0f) < 0.3f;
            if (smoke) {
                spawn_fx(boss, ex, carriageY + 8.0f + fx_noise(boss, 2.0f) * 14.0f,
                         (fx_noise(boss, 3.0f) - 0.5f) * 30.0f, -30.0f - fx_noise(boss, 4.0f) * 40.0f,
                         0.75f, 5.0f, 0.55f, 0.54f, 0.62f, -25.0f);
            } else {
                spawn_fx(boss, ex, carriageY - 6.0f + fx_noise(boss, 2.0f) * 20.0f,
                         (fx_noise(boss, 3.0f) - 0.5f) * 60.0f, -50.0f - fx_noise(boss, 4.0f) * 110.0f,
                         0.6f, 3.0f, 1.0f, 0.5f + 0.3f * fx_noise(boss, 6.0f), 0.2f, -45.0f);
            }
        }
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 1.35f;
            int b = boss.burstIndex % 2;
            boss.burstIndex++;
            fire_aimed_saw(boss, boss.bladeX[b], carriageY + 16.0f, playerX, playerY,
                           185.0f, 10.0f, 8);
            burst_fx(boss, boss.bladeX[b], carriageY + 16.0f, 5, 0.0f, TAU_F, 60.0f, 180.0f,
                     0.22f, 3.0f, 0.9f, 0.93f, 1.0f, 60.0f);
        }
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::ShredderSweep;
            boss.stateTimer = 0.0f;
            boss.stateDuration = SHRED_SWEEP_TIME;
            boss.fireTimer = 0.7f;
            boss.burstIndex = 0;
            boss.beamCharge = 0.0f;
            boss.beamActive = 0.0f;
            burst_fx(boss, boss.moveX, carriageY, 8, 0.0f, TAU_F, 60.0f, 160.0f, 0.3f, 3.0f,
                     0.82f, 0.86f, 0.97f, 40.0f);
        }
    }
}


static void update_leviathan(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                             float playerX, float playerY) {
    boss.movePhase += dt;
    bool exposing = (boss.state == BossState::LeviathanExpose);
    float center = shaftWidth * 0.5f;

    float headX, headY;
    if (!exposing) {
        float t = boss.movePhase * 0.95f;
        headX = center + std::sin(t) * (shaftWidth * 0.5f - 150.0f);
        headY = cameraTopY + 165.0f + std::sin(boss.movePhase * 1.9f) * 40.0f;
    } else {
        // Slow lateral sway while the emitter iris is open.
        float target = center + std::sin(boss.movePhase * 0.5f + 1.0f) * 150.0f;
        boss.moveX += (target - boss.moveX) * (1.0f - std::exp(-2.0f * dt));
        headX = boss.moveX;
        headY = cameraTopY + 152.0f + std::sin(boss.movePhase * 1.4f) * 14.0f;
    }
    if (headX < 120.0f) headX = 120.0f;
    if (headX > shaftWidth - 120.0f) headX = shaftWidth - 120.0f;
    boss.moveX = headX;
    boss.beamActive = 0.0f;
    boss.spinAngle += dt * (exposing ? 1.4f : 2.6f);

    // Emitter lens (weak point when the iris opens) sits at the turret centre.
    boss.x = headX;
    boss.y = headY + 4.0f;
    boss.bodyCenterX = headX;
    boss.bodyCenterY = headY + 8.0f;
    boss.bodyWidth = 260.0f;
    boss.bodyHeight = 110.0f;

    set_hazard(boss, 0, headX - 58.0f, headY - 32.0f, 116.0f, 84.0f, LEVI_CONTACT_DAMAGE);

    float lensX = headX;
    float lensY = headY + 4.0f;

    if (!exposing) {
        // Laser pointer: the red sight line chases the player, then locks and
        // fires a straight beam along the pointed direction.
        float t = boss.stateTimer;
        float starts[2] = { POINTER_1_START, POINTER_2_START };
        bool tele = false;
        bool firing = false;
        float charge = 0.0f;
        for (int e = 0; e < 2; e++) {
            float s0 = starts[e];
            if (t >= s0 && t < s0 + POINTER_TELEGRAPH) {
                tele = true;
                charge = (t - s0) / POINTER_TELEGRAPH;
            } else if (t >= s0 + POINTER_TELEGRAPH && t < s0 + POINTER_TELEGRAPH + POINTER_FIRE) {
                firing = true;
                charge = 1.0f;
            }
        }
        boss.beamCharge = charge;
        boss.beamActive = firing ? 1.0f : 0.0f;
        if (tele) {
            boss.pressX = playerX;
            boss.pressY = playerY;
            boss.pressFromX = lensX;
            boss.pressFromY = lensY;
            // Red charging sparks converge on the emitter lens.
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.035f;
                float a = fx_noise(boss, 1.0f) * TAU_F;
                float rad = 64.0f + fx_noise(boss, 2.0f) * 50.0f;
                float dxs = std::cos(a) * rad;
                float dys = std::sin(a) * rad;
                bool hot = fx_noise(boss, 5.0f) < 0.35f;
                spawn_fx(boss, lensX + dxs, lensY + dys, -dxs * 5.5f, -dys * 5.5f,
                         0.15f, 3.0f, 1.0f, hot ? 0.9f : 0.42f, hot ? 0.7f : 0.3f, 0.0f);
            }
        } else if (firing) {
            float dx = boss.pressX - boss.pressFromX;
            float dy = boss.pressY - boss.pressFromY;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1.0f) { dx = 0.0f; dy = 1.0f; len = 1.0f; }
            float ux = dx / len;
            float uy = dy / len;
            float span = 1050.0f;
            float step = span / (float)POINTER_LASER_SAMPLES;
            for (int i = 0; i < POINTER_LASER_SAMPLES; i++) {
                float s = 96.0f + step * ((float)i + 0.5f);
                float bx = boss.pressFromX + ux * s;
                float by = boss.pressFromY + uy * s;
                set_hazard(boss, 1 + i, bx - 22.0f, by - 22.0f, 44.0f, 44.0f, POINTER_LASER_DAMAGE);
            }
            // Emitter flash + sparks shed along the laser beam.
            burst_fx(boss, lensX + ux * 12.0f, lensY + uy * 12.0f, 4, std::atan2(uy, ux), 1.2f,
                     140.0f, 380.0f, 0.2f, 3.0f, 1.0f, 0.55f, 0.35f, 0.0f);
            boss.fxTimer -= dt;
            if (boss.fxTimer <= 0.0f) {
                boss.fxTimer = 0.04f;
                float dist = 110.0f + fx_noise(boss, 1.0f) * 760.0f;
                float px = boss.pressFromX + ux * dist;
                float py = boss.pressFromY + uy * dist;
                spawn_fx(boss, px + (fx_noise(boss, 2.0f) - 0.5f) * 16.0f,
                         py + (fx_noise(boss, 3.0f) - 0.5f) * 16.0f,
                         -uy * (fx_noise(boss, 4.0f) - 0.5f) * 220.0f + ux * 120.0f,
                         ux * (fx_noise(boss, 4.0f) - 0.5f) * 220.0f + uy * 120.0f,
                         0.24f, 3.0f, 1.0f, 0.62f + 0.3f * fx_noise(boss, 5.0f), 0.3f, 60.0f);
            }
        } else {
            boss.pressFromX = lensX;
            boss.pressFromY = lensY;
        }

        // Slow ring burst of ink orbs.
        boss.secondaryTimer -= dt;
        if (boss.secondaryTimer <= 0.0f) {
            boss.secondaryTimer = 2.7f;
            const int RING = 9;
            float base = boss.age * 0.9f;
            for (int k = 0; k < RING; k++) {
                float a = base + (float)k * TAU_F / (float)RING;
                spawn_shot(boss, BossShotType::InkOrb, lensX, lensY,
                           std::cos(a) * 165.0f, std::sin(a) * 165.0f,
                           7.0f, 7, 0.30f, 0.80f, 1.0f, 0.0f, 5.0f, 0.0f);
            }
            burst_fx(boss, lensX, lensY, 9, 0.0f, TAU_F, 90.0f, 220.0f, 0.3f, 3.0f,
                     0.30f, 0.80f, 1.0f, 40.0f);
        }
        if (boss.stateTimer >= LEVI_HUNT_TIME) {
            boss.state = BossState::LeviathanExpose;
            boss.stateTimer = 0.0f;
            boss.stateDuration = LEVI_EXPOSE_TIME;
            begin_window(boss, LEVI_EXPOSE_TIME, LEVI_WINDOW_CAP);
            boss.fireTimer = 0.9f;
            boss.secondaryTimer = 2.0f;
            boss.beamCharge = 0.0f;
            boss.beamActive = 0.0f;
            burst_fx(boss, lensX, lensY, 14, 0.0f, TAU_F, 90.0f, 260.0f, 0.38f, 3.0f,
                     0.55f, 0.85f, 1.0f, 60.0f);
        }
    } else {
        boss.beamCharge = 0.0f;
        boss.beamActive = 0.0f;
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.05f;
            float a = fx_noise(boss, 1.0f) * TAU_F;
            float rad = 22.0f + fx_noise(boss, 2.0f) * 12.0f;
            spawn_fx(boss, lensX + std::cos(a) * rad, lensY + std::sin(a) * rad,
                     -std::cos(a) * 24.0f, -40.0f - fx_noise(boss, 3.0f) * 70.0f,
                     0.55f, 3.0f, 1.0f, 0.72f, 0.36f, -30.0f);
        }
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 1.25f;
            fire_aimed_fan(boss, lensX, lensY + 10.0f, playerX, playerY, 1, 0.0f, 215.0f,
                           7.0f, 6, 1.0f, 0.55f, 0.28f);
            burst_fx(boss, lensX, lensY + 14.0f, 6, PI_F * 0.5f, 1.8f, 70.0f, 200.0f, 0.28f, 3.0f,
                     1.0f, 0.58f, 0.28f, 90.0f);
        }
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::LeviathanHunt;
            boss.stateTimer = 0.0f;
            boss.stateDuration = LEVI_HUNT_TIME;
            boss.fireTimer = 0.5f;
            boss.secondaryTimer = 1.2f;
            boss.burstIndex = 0;
            burst_fx(boss, lensX, lensY, 8, 0.0f, TAU_F, 60.0f, 170.0f, 0.3f, 3.0f,
                     0.6f, 0.85f, 1.0f, 40.0f);
        }
    }
}

static void update_angler(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                          float playerX, float playerY) {
    boss.movePhase += dt;
    bool exposing = (boss.state == BossState::AnglerLure);
    float center = shaftWidth * 0.5f;
    float bodyY = cameraTopY + 176.0f + std::sin(boss.movePhase * 1.3f) * 10.0f;

    float amp = exposing ? 90.0f : 130.0f;
    float target = center + std::sin(boss.movePhase * (exposing ? 0.5f : 0.7f)) * amp;
    boss.moveX += (target - boss.moveX) * (1.0f - std::exp(-2.4f * dt));
    if (boss.moveX < 130.0f) boss.moveX = 130.0f;
    if (boss.moveX > shaftWidth - 130.0f) boss.moveX = shaftWidth - 130.0f;
    boss.pressY = 0.0f;

    // Core hatch (weak point) sits at the pod's porthole.
    boss.x = boss.moveX;
    boss.y = bodyY - 12.0f;
    boss.bodyCenterX = boss.moveX;
    boss.bodyCenterY = bodyY - 4.0f;
    boss.bodyWidth = 150.0f;
    boss.bodyHeight = 190.0f;

    set_hazard(boss, 0, boss.moveX - 34.0f, bodyY - 52.0f, 68.0f, 112.0f, ANGLER_BITE_DAMAGE);

    float muzzleX = boss.moveX;
    float muzzleY = bodyY + 46.0f;

    if (!exposing) {
        // Exhaust smoke curling from the pod vents.
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.12f;
            float side = (fx_noise(boss, 1.0f) < 0.5f) ? -1.0f : 1.0f;
            spawn_fx(boss, boss.moveX + side * (46.0f + fx_noise(boss, 2.0f) * 10.0f),
                     bodyY + 8.0f + fx_noise(boss, 3.0f) * 16.0f,
                     side * 16.0f, -26.0f - fx_noise(boss, 4.0f) * 36.0f,
                     0.6f, 4.0f, 0.62f, 0.62f, 0.70f, -25.0f);
        }
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 1.25f;
            fire_lob(boss, muzzleX, muzzleY, playerX, playerY, ANGLER_GRENADE_DAMAGE,
                     1.0f, 0.68f, 0.30f);
            burst_fx(boss, muzzleX, muzzleY + 2.0f, 6, PI_F * 0.5f, 1.5f, 40.0f, 130.0f, 0.35f, 4.0f,
                     0.95f, 0.66f, 0.30f, 90.0f);
            burst_fx(boss, muzzleX, muzzleY + 2.0f, 4, PI_F * 0.5f, 1.2f, 20.0f, 70.0f, 0.5f, 4.0f,
                     0.62f, 0.62f, 0.70f, -35.0f);
        }
        boss.secondaryTimer -= dt;
        if (boss.secondaryTimer <= 0.0f) {
            boss.secondaryTimer = 4.2f;
            for (int k = -1; k <= 1; k++) {
                fire_lob(boss, muzzleX, muzzleY, playerX + (float)k * 88.0f, playerY,
                         ANGLER_GRENADE_DAMAGE, 1.0f, 0.68f, 0.30f);
            }
            burst_fx(boss, muzzleX, muzzleY + 2.0f, 10, PI_F * 0.5f, 1.9f, 40.0f, 150.0f, 0.38f, 4.0f,
                     0.95f, 0.66f, 0.30f, 110.0f);
            burst_fx(boss, muzzleX, muzzleY + 2.0f, 6, PI_F * 0.5f, 1.4f, 20.0f, 80.0f, 0.55f, 5.0f,
                     0.62f, 0.62f, 0.70f, -35.0f);
        }
        if (boss.stateTimer >= ANGLER_HUNT_TIME) {
            boss.state = BossState::AnglerLure;
            boss.stateTimer = 0.0f;
            boss.stateDuration = ANGLER_LURE_TIME;
            begin_window(boss, ANGLER_LURE_TIME, ANGLER_WINDOW_CAP);
            boss.fireTimer = 1.1f;
            burst_fx(boss, boss.x, boss.y, 12, 0.0f, TAU_F, 90.0f, 240.0f, 0.38f, 3.0f,
                     1.0f, 0.72f, 0.32f, 70.0f);
        }
    } else {
        boss.fxTimer -= dt;
        if (boss.fxTimer <= 0.0f) {
            boss.fxTimer = 0.05f;
            float a = fx_noise(boss, 1.0f) * TAU_F;
            float rad = 22.0f + fx_noise(boss, 2.0f) * 12.0f;
            spawn_fx(boss, boss.x + std::cos(a) * rad, boss.y + std::sin(a) * rad,
                     -std::cos(a) * 24.0f, -45.0f - fx_noise(boss, 3.0f) * 75.0f,
                     0.55f, 3.0f, 1.0f, 0.70f + 0.25f * fx_noise(boss, 4.0f), 0.30f, -30.0f);
        }
        boss.fireTimer -= dt;
        if (boss.fireTimer <= 0.0f) {
            boss.fireTimer = 1.5f;
            fire_lob(boss, muzzleX, muzzleY, playerX, playerY, ANGLER_GRENADE_DAMAGE,
                     1.0f, 0.68f, 0.30f);
            burst_fx(boss, muzzleX, muzzleY + 2.0f, 6, PI_F * 0.5f, 1.5f, 40.0f, 130.0f, 0.35f, 4.0f,
                     1.0f, 0.72f, 0.32f, 90.0f);
        }
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::AnglerHunt;
            boss.stateTimer = 0.0f;
            boss.stateDuration = ANGLER_HUNT_TIME;
            boss.fireTimer = 0.7f;
            boss.secondaryTimer = 2.0f;
            burst_fx(boss, boss.x, boss.y, 8, 0.0f, TAU_F, 60.0f, 170.0f, 0.3f, 3.0f,
                     1.0f, 0.78f, 0.4f, 40.0f);
        }
    }
}

static void update_jelly(Boss& boss, float dt, float cameraTopY, float shaftWidth,
                         float playerX, float playerY) {
    (void)playerX;
    (void)playerY;
    boss.movePhase += dt;
    bool exposing = (boss.state == BossState::JellyExpose);
    float center = shaftWidth * 0.5f;
    float amp = exposing ? 70.0f : 190.0f;
    float targetX = center + std::sin(boss.movePhase * (exposing ? 0.45f : 0.55f)) * amp;
    boss.moveX += (targetX - boss.moveX) * (1.0f - std::exp(-2.2f * dt));
    if (boss.moveX < 120.0f) boss.moveX = 120.0f;
    if (boss.moveX > shaftWidth - 120.0f) boss.moveX = shaftWidth - 120.0f;

    float pulse = std::sin(boss.age * (exposing ? 5.0f : 2.4f));
    float bodyY = cameraTopY + 128.0f + pulse * (exposing ? 3.0f : 5.0f);

    // Core alcove (weak point) sits at the centre of the cube's front face.
    boss.x = boss.moveX;
    boss.y = bodyY;
    boss.bodyCenterX = boss.moveX;
    boss.bodyCenterY = bodyY;
    boss.bodyWidth = 112.0f;
    boss.bodyHeight = 104.0f;

    set_hazard(boss, 0, boss.moveX - 56.0f, bodyY - 52.0f, 112.0f, 104.0f, JELLY_TENTACLE_DAMAGE);

    // Drop a fresh solder cyborg from the underside at a steady pace.  The game
    // loop consumes the pending drop and caps how many are alive at once.
    boss.fireTimer -= dt;
    if (boss.fireTimer <= 0.0f) {
        boss.fireTimer = exposing ? 2.9f : 2.6f;
        boss.dropPending = true;
        boss.dropX = boss.moveX + ((boss.burstIndex & 1) ? 22.0f : -22.0f) - 11.0f;
        boss.dropY = bodyY + 44.0f;
        boss.burstIndex++;
        burst_fx(boss, boss.dropX + 11.0f, boss.dropY, 8, PI_F * 0.5f, 1.8f, 40.0f, 150.0f, 0.34f, 3.0f,
                 0.55f, 1.0f, 0.45f, 70.0f);
        burst_fx(boss, boss.dropX + 11.0f, boss.dropY, 3, PI_F * 0.5f, 1.0f, 30.0f, 90.0f, 0.24f, 3.0f,
                 0.9f, 1.0f, 0.8f, 0.0f);
    }

    // Pixel ambience: green reactor embers when exposed, dripping solder
    // sparks while drifting.
    boss.fxTimer -= dt;
    if (boss.fxTimer <= 0.0f) {
        if (exposing) {
            boss.fxTimer = 0.05f;
            float a = fx_noise(boss, 1.0f) * TAU_F;
            float rad = 18.0f + fx_noise(boss, 2.0f) * 14.0f;
            spawn_fx(boss, boss.x + std::cos(a) * rad, bodyY + std::sin(a) * rad,
                     -std::cos(a) * 26.0f, -45.0f - fx_noise(boss, 3.0f) * 80.0f,
                     0.55f, 3.0f, 0.5f + 0.3f * fx_noise(boss, 4.0f), 1.0f, 0.5f, -30.0f);
        } else {
            boss.fxTimer = 0.13f;
            spawn_fx(boss, boss.moveX - 44.0f + fx_noise(boss, 1.0f) * 88.0f, bodyY + 46.0f,
                     (fx_noise(boss, 2.0f) - 0.5f) * 24.0f, 30.0f + fx_noise(boss, 3.0f) * 70.0f,
                     0.75f, 2.0f, 0.35f, 0.9f, 0.45f, 200.0f);
        }
    }

    if (exposing) {
        if (window_done(boss)) {
            end_window(boss);
            boss.state = BossState::JellyDrift;
            boss.stateTimer = 0.0f;
            boss.stateDuration = JELLY_DRIFT_TIME;
            boss.fireTimer = 1.6f;
            boss.burstIndex = 0;
            burst_fx(boss, boss.x, bodyY, 8, 0.0f, TAU_F, 60.0f, 170.0f, 0.3f, 3.0f,
                     0.45f, 0.95f, 0.5f, 40.0f);
        }
    } else if (boss.stateTimer >= JELLY_DRIFT_TIME) {
        boss.state = BossState::JellyExpose;
        boss.stateTimer = 0.0f;
        boss.stateDuration = JELLY_EXPOSE_TIME;
        begin_window(boss, JELLY_EXPOSE_TIME, JELLY_WINDOW_CAP);
        boss.fireTimer = 1.5f;
        burst_fx(boss, boss.x, bodyY, 14, 0.0f, TAU_F, 90.0f, 250.0f, 0.38f, 3.0f,
                 0.5f, 1.0f, 0.5f, 60.0f);
    }
}

void boss_update(Boss& boss, float deltaTime, float cameraTopY, float shaftWidth,
                 float playerX, float playerY, float printerX) {
    if (boss.health <= 0 || boss.state == BossState::Dormant) return;

    float dt = deltaTime;
    boss.age += dt;
    boss.stateTimer += dt;
    boss.cameraTopY = cameraTopY;
    boss.shaftWidth = shaftWidth;

    if (boss.hitFlashTimer > 0.0f) {
        boss.hitFlashTimer -= dt;
        if (boss.hitFlashTimer < 0.0f) boss.hitFlashTimer = 0.0f;
    }
    if (boss.weakPointExposed) {
        boss.exposureTimer -= dt;
        if (boss.exposureTimer < 0.0f) boss.exposureTimer = 0.0f;
    }
    for (int i = 0; i < MAX_BOSS_HAZARDS; i++) boss.hazards[i].active = false;

    update_shots(boss, dt);

    switch (boss.type) {
        case BossType::PrinterCore:
            update_printer(boss, dt, cameraTopY, playerX, playerY, printerX);
            break;
        case BossType::Embosser:
            update_embosser(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        case BossType::InkHydra:
            update_hydra(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        case BossType::Shredder:
            update_shredder(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        case BossType::VoidLeviathan:
            update_leviathan(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        case BossType::VoidAngler:
            update_angler(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        case BossType::NebulaJelly:
            update_jelly(boss, dt, cameraTopY, shaftWidth, playerX, playerY);
            break;
        default:
            break;
    }
    update_fx(boss, dt);
}

// ---------------------------------------------------------------------------
// Damage & collision
// ---------------------------------------------------------------------------

int boss_damage(Boss& boss, int amount) {
    if (!boss.weakPointExposed || boss.health <= 0 || amount <= 0) return 0;

    float remainingPhase = boss.phaseDamageCap - boss.phaseDamageDealt;
    if (remainingPhase <= 0.0f) return 0;

    int allowed = (int)remainingPhase;
    if (allowed <= 0) return 0;
    if (amount > allowed) amount = allowed;
    if (amount > boss.health) amount = boss.health;

    boss.health -= amount;
    boss.phaseDamageDealt += (float)amount;
    boss.hitFlashTimer = HIT_FLASH_DURATION;
    audio_play(Sfx::BossHit);
    return amount;
}

static bool bullet_overlaps_weak_point(const Boss& boss, const Bullet& bullet) {
    float left = boss.x - boss.width * 0.5f;
    float top = boss.y - boss.height * 0.5f;
    return bullet.x >= left && bullet.x <= left + boss.width &&
           bullet.y >= top && bullet.y <= top + boss.height;
}

int boss_apply_bullet_hits(Boss& boss, BulletSystem& bullets, ExplosionSystem& explosions) {
    if (!boss.weakPointExposed) return 0;

    int totalDealt = 0;
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet& bullet = bullets.bullets[i];
        if (!bullet.active) continue;
        if (!bullet_overlaps_weak_point(boss, bullet)) continue;

        int dealt = boss_damage(boss, bullet.damage);
        totalDealt += dealt;

        if (dealt > 0) {
            float ar = 1.0f, ag = 0.8f, ab = 0.4f;
            boss_accent_color(boss.type, &ar, &ag, &ab);
            float ang = std::atan2(-bullet.velocityY, -bullet.velocityX);
            burst_fx(boss, bullet.x, bullet.y, 5, ang, 1.8f, 70.0f, 210.0f, 0.24f, 3.0f,
                     1.0f, 0.92f, 0.55f, 140.0f);
            burst_fx(boss, bullet.x, bullet.y, 4, ang, 1.6f, 50.0f, 170.0f, 0.28f, 3.0f,
                     ar, ag, ab, 80.0f);
        }
        if (bullet.upgrade == BulletUpgrade::Explosive) {
            explosion_system_spawn(explosions, bullet.x, bullet.y, 75.0f);
        }
        bullet.active = false;
    }
    return totalDealt;
}

int boss_apply_area_damage(Boss& boss, float x, float y, float radius, int damage) {
    if (!boss.weakPointExposed) return 0;

    float halfW = boss.width * 0.5f;
    float halfH = boss.height * 0.5f;
    float closestX = x;
    if (closestX < boss.x - halfW) closestX = boss.x - halfW;
    if (closestX > boss.x + halfW) closestX = boss.x + halfW;

    float closestY = y;
    if (closestY < boss.y - halfH) closestY = boss.y - halfH;
    if (closestY > boss.y + halfH) closestY = boss.y + halfH;

    float dx = closestX - x;
    float dy = closestY - y;
    if (dx * dx + dy * dy > radius * radius) return 0;

    int dealt = boss_damage(boss, damage);
    if (dealt > 0) {
        float ar = 1.0f, ag = 0.8f, ab = 0.4f;
        boss_accent_color(boss.type, &ar, &ag, &ab);
        burst_fx(boss, closestX, closestY, 8, 0.0f, TAU_F, 80.0f, 230.0f, 0.3f, 3.0f,
                 1.0f, 0.9f, 0.5f, 180.0f);
        burst_fx(boss, closestX, closestY, 6, 0.0f, TAU_F, 60.0f, 180.0f, 0.32f, 3.0f,
                 ar, ag, ab, 120.0f);
    }
    return dealt;
}

bool boss_hazard_hits_player(const Boss& boss, float px, float py, float pw, float ph,
                              int* outDamage) {
    for (int i = 0; i < MAX_BOSS_HAZARDS; i++) {
        const BossHazard& h = boss.hazards[i];
        if (!h.active) continue;
        if (aabb_overlap(px, py, pw, ph, h.x, h.y, h.width, h.height)) {
            if (outDamage) *outDamage = h.damage;
            return true;
        }
    }
    return false;
}

bool boss_shot_hits_player(Boss& boss, float px, float py, float pw, float ph,
                            int* outDamage) {
    for (int i = 0; i < MAX_BOSS_SHOTS; i++) {
        BossShot& shot = boss.shots[i];
        if (!shot.active) continue;
        float closestX = clampf(shot.x, px, px + pw);
        float closestY = clampf(shot.y, py, py + ph);
        float dx = shot.x - closestX;
        float dy = shot.y - closestY;
        if (dx * dx + dy * dy <= shot.radius * shot.radius) {
            if (outDamage) *outDamage = shot.damage;
            burst_fx(boss, shot.x, shot.y, 8, 0.0f, TAU_F, 60.0f, 180.0f, 0.3f, 3.0f,
                     shot.r, shot.g, shot.b, 140.0f);
            burst_fx(boss, shot.x, shot.y, 4, 0.0f, TAU_F, 40.0f, 120.0f, 0.22f, 3.0f,
                     1.0f, 1.0f, 0.9f, 0.0f);
            shot.active = false;
            return true;
        }
    }
    return false;
}

void boss_spawn_death_explosions(const Boss& boss, ExplosionSystem& explosions) {
    float cx = boss.bodyCenterX;
    float cy = boss.bodyCenterY;
    float bw = boss.bodyWidth > 40.0f ? boss.bodyWidth : 40.0f;
    float bh = boss.bodyHeight > 40.0f ? boss.bodyHeight : 40.0f;
    explosion_system_spawn(explosions, cx, cy, 60.0f);
    for (int i = 0; i < 8; i++) {
        float a = (float)i * 0.785398f + 0.3f;
        float dx = std::cos(a) * bw * 0.36f;
        float dy = std::sin(a) * bh * 0.36f;
        explosion_system_spawn(explosions, cx + dx, cy + dy, 30.0f + (float)(i % 3) * 10.0f);
    }
}

// ---------------------------------------------------------------------------
// Pixel-art rendering helpers
// ---------------------------------------------------------------------------

// Hollow square ring built from four rects; the chunky pixel-art equivalent
// of renderer_draw_circle for shockwaves, glows and bursts.
static void draw_pixel_ring(float cx, float cy, float half, float thick,
                            float r, float g, float b, float a) {
    if (half <= 0.0f || thick <= 0.0f) return;
    if (thick > half) thick = half;
    renderer_draw_rect(cx - half, cy - half, half * 2.0f, thick, r, g, b, a);
    renderer_draw_rect(cx - half, cy + half - thick, half * 2.0f, thick, r, g, b, a);
    renderer_draw_rect(cx - half, cy - half + thick, thick, half * 2.0f - thick * 2.0f, r, g, b, a);
    renderer_draw_rect(cx + half - thick, cy - half + thick, thick, half * 2.0f - thick * 2.0f, r, g, b, a);
}

// A square puff of steam / smoke / muzzle flare (pixel-art round blob).
static void draw_pixel_puff(float cx, float cy, float half, float r, float g, float b, float a) {
    if (half <= 0.0f) return;
    renderer_draw_rect(cx - half, cy - half, half * 2.0f, half * 2.0f, r, g, b, a);
    renderer_draw_rect(cx - half * 0.5f, cy - half * 0.5f, half, half, 1.0f, 1.0f, 1.0f, a * 0.55f);
}

// Fat pixel hose following a quadratic bezier, built from 4 px grid-snapped
// square links: dark outline, steel body, bright highlight pass.
static void draw_pixel_hose(float ax, float ay, float cx, float cy, float bx, float by) {
    static const float TH[3] = { 12.0f, 8.0f, 4.0f };
    static const float CR[3] = { 0.05f, 0.38f, 0.66f };
    static const float CG[3] = { 0.06f, 0.42f, 0.72f };
    static const float CB[3] = { 0.09f, 0.54f, 0.86f };
    static const float CA[3] = { 1.0f, 1.0f, 0.85f };
    const int SEGS = 11;
    for (int pass = 0; pass < 3; pass++) {
        float th = TH[pass];
        for (int k = 0; k <= SEGS; k++) {
            float t = (float)k / (float)SEGS;
            float u = 1.0f - t;
            float x = u * u * ax + 2.0f * u * t * cx + t * t * bx;
            float y = u * u * ay + 2.0f * u * t * cy + t * t * by;
            x = std::floor(x / 4.0f) * 4.0f;
            y = std::floor(y / 4.0f) * 4.0f;
            renderer_draw_rect(x - th * 0.5f, y - th * 0.5f, th, th, CR[pass], CG[pass], CB[pass], CA[pass]);
        }
    }
}

// ---------------------------------------------------------------------------
// THE EMBOSSER rendering
// ---------------------------------------------------------------------------

static void draw_embosser(const Boss& boss) {
    float px = boss.pressX;
    float py = boss.pressY;
    float left = px - EMBOSS_PRESS_W * 0.5f;
    float top = py - EMBOSS_PRESS_H * 0.5f;
    float bottom = py + EMBOSS_PRESS_H * 0.5f;

    // Warning column + locked landing zone while aiming.
    if (boss.state == BossState::EmbossAim) {
        bool locked = boss.stateTimer >= EMBOSS_LOCK_TIME;
        float pulse = 0.5f + 0.5f * std::sin(boss.age * (locked ? 26.0f : 14.0f));
        float colX = boss.pressTargetX - EMBOSS_PRESS_W * 0.5f;
        float colTop = boss.cameraTopY + 40.0f;
        float colBottom = boss.pressTargetY + EMBOSS_PRESS_H * 0.5f;
        float strength = locked ? 1.0f : 0.55f;
        renderer_draw_rect(colX, colTop, EMBOSS_PRESS_W, colBottom - colTop,
                           1.0f, 0.15f, 0.15f, (0.06f + 0.07f * pulse) * strength);
        for (float y = colTop; y < colBottom - 16.0f; y += 28.0f) {
            float al = (0.45f + 0.45f * pulse) * strength;
            renderer_draw_rect(colX, y, 4.0f, 16.0f, 1.0f, 0.25f, 0.2f, al);
            renderer_draw_rect(colX + EMBOSS_PRESS_W - 4.0f, y, 4.0f, 16.0f, 1.0f, 0.25f, 0.2f, al);
        }
        // Ghost of where the press will land.
        float landAl = (0.10f + 0.10f * pulse) * strength;
        renderer_draw_rect(colX, colBottom - EMBOSS_PRESS_H, EMBOSS_PRESS_W, EMBOSS_PRESS_H,
                           1.0f, 0.2f, 0.15f, landAl);
        renderer_draw_rect(colX - 3.0f, colBottom - EMBOSS_PRESS_H - 3.0f, EMBOSS_PRESS_W + 6.0f, 4.0f,
                           1.0f, 0.3f, 0.2f, 0.6f + 0.35f * pulse);
        renderer_draw_rect(colX, colBottom - 4.0f, EMBOSS_PRESS_W, 4.0f,
                           1.0f, 0.3f, 0.2f, 0.6f + 0.35f * pulse);
    }

    // Hydraulic struts + main piston rod up to the gantry.
    float rodTop = boss.cameraTopY + 6.0f;
    if (bottom > rodTop) {
        for (int side = -1; side <= 1; side += 2) {
            float sx = px + (float)side * 62.0f;
            renderer_draw_rect(sx - 7.0f, rodTop, 14.0f, top - rodTop, 0.05f, 0.06f, 0.09f, 1.0f);
            renderer_draw_rect(sx - 4.0f, rodTop, 8.0f, top - rodTop, 0.30f, 0.34f, 0.44f, 1.0f);
            renderer_draw_rect(sx - 3.0f, rodTop, 2.0f, top - rodTop, 0.55f, 0.61f, 0.76f, 0.8f);
            for (float cy = rodTop + 14.0f; cy < top - 8.0f; cy += 36.0f) {
                renderer_draw_rect(sx - 7.0f, cy, 14.0f, 6.0f, 0.05f, 0.06f, 0.09f, 1.0f);
                renderer_draw_rect(sx - 5.0f, cy + 1.0f, 10.0f, 4.0f, 0.44f, 0.48f, 0.60f, 1.0f);
                renderer_draw_rect(sx - 4.0f, cy + 1.0f, 3.0f, 2.0f, 0.70f, 0.76f, 0.90f, 1.0f);
            }
        }
        float rodW = 42.0f;
        renderer_draw_rect(px - rodW * 0.5f - 3.0f, rodTop, rodW + 6.0f, top - rodTop,
                           0.05f, 0.06f, 0.09f, 1.0f);
        int band = 0;
        for (float y = rodTop; y < top; y += 22.0f) {
            float segH = 22.0f;
            if (y + segH > top) segH = top - y;
            float shade = (band % 2 == 0) ? 0.36f : 0.25f;
            renderer_draw_rect(px - rodW * 0.5f, y, rodW, segH, shade, shade + 0.04f, shade + 0.13f, 1.0f);
            band++;
        }
        renderer_draw_rect(px - rodW * 0.5f + 6.0f, rodTop, 5.0f, top - rodTop,
                           0.64f, 0.70f, 0.84f, 0.45f);
    }

    // Drop shadow + pixel-art press block.
    const BossSpriteSet& sp = boss_sprites_get();
    renderer_draw_rect(left + 6.0f, top + 6.0f, EMBOSS_PRESS_W, EMBOSS_PRESS_H, 0.0f, 0.0f, 0.0f, 0.22f);
    renderer_draw_rect(left - 3.0f, top - 3.0f, EMBOSS_PRESS_W + 6.0f, EMBOSS_PRESS_H + 6.0f,
                       0.05f, 0.06f, 0.09f, 1.0f);
    sprite_draw(sp.embossPress, left, top, 2.0f, false);
    if (boss.hitFlashTimer > 0.0f && boss.weakPointExposed) {
        renderer_draw_rect(left, top, EMBOSS_PRESS_W, EMBOSS_PRESS_H, 1.0f, 0.95f, 0.85f, 0.28f);
    }

    // Hot die plate (weak point) recessed into the underside.
    float dieX = px - 62.0f;
    float dieY = bottom - 16.0f;
    float dieW = 124.0f;
    float dieH = 18.0f;
    renderer_draw_rect(dieX - 4.0f, bottom - 20.0f, dieW + 8.0f, 20.0f, 0.05f, 0.06f, 0.09f, 1.0f);
    if (boss.weakPointExposed) {
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 10.0f);
        renderer_draw_rect(dieX - 10.0f, dieY - 4.0f, dieW + 20.0f, dieH + 12.0f,
                           1.0f, 0.45f, 0.1f, 0.14f + 0.10f * pulse);
        renderer_draw_rect(dieX - 3.0f, dieY + 2.0f, dieW + 6.0f, dieH + 8.0f,
                           1.0f, 0.55f, 0.15f, 0.22f + 0.14f * pulse);
        renderer_draw_rect(dieX, dieY, dieW, dieH, 0.85f, 0.30f, 0.08f, 1.0f);
        renderer_draw_rect(dieX, dieY + 4.0f, dieW, dieH - 4.0f, 1.0f, 0.52f, 0.12f, 1.0f);
        renderer_draw_rect(dieX + 6.0f, dieY + 9.0f, dieW - 12.0f, dieH - 9.0f, 1.0f, 0.82f, 0.30f, 1.0f);
        renderer_draw_rect(dieX + 18.0f, dieY + 12.0f, dieW - 36.0f, 4.0f, 1.0f, 0.97f, 0.75f, 0.9f);
        for (float gx = dieX + 10.0f; gx < dieX + dieW - 8.0f; gx += 14.0f) {
            renderer_draw_rect(gx, dieY + 5.0f, 3.0f, dieH - 5.0f, 0.45f, 0.15f, 0.05f, 0.6f);
        }
        for (int e = 0; e < 6; e++) {
            float life = std::fmod(boss.age * (0.7f + 0.25f * (float)(e % 3)) + (float)e * 0.37f, 1.0f);
            float ex = px - 50.0f + (float)((e * 37) % 100);
            float ey = bottom - life * 46.0f;
            float es = 3.0f - life * 2.0f;
            renderer_draw_rect(ex, ey, es, es, 1.0f, 0.70f, 0.25f, 0.9f * (1.0f - life));
        }
    } else {
        renderer_draw_rect(dieX, dieY, dieW, dieH, 0.20f, 0.23f, 0.30f, 1.0f);
        renderer_draw_rect(dieX, dieY, dieW, 3.0f, 0.42f, 0.46f, 0.58f, 1.0f);
        for (float gx = dieX + 10.0f; gx < dieX + dieW - 6.0f; gx += 14.0f) {
            renderer_draw_rect(gx, dieY + 4.0f, 5.0f, dieH - 6.0f, 0.08f, 0.09f, 0.12f, 0.9f);
        }
    }

    // Impact flash + flying dust and debris after a slam.
    if (boss.impactTimer > 0.0f) {
        float p = 1.0f - clampf(boss.impactTimer / 0.35f, 0.0f, 1.0f);
        float bx = boss.pressX;
        float by = boss.pressY + EMBOSS_PRESS_H * 0.5f;
        draw_pixel_ring(bx, by, 24.0f + 44.0f * p, 8.0f, 1.0f, 0.7f, 0.3f, 0.22f * (1.0f - p));
        draw_pixel_ring(bx, by, 12.0f + 26.0f * p, 6.0f, 1.0f, 0.9f, 0.55f, 0.30f * (1.0f - p));
        for (int i = 0; i < 12; i++) {
            float dir = (i % 2 == 0) ? -1.0f : 1.0f;
            float spread = 0.5f + 0.22f * (float)(i / 2);
            float dist = 40.0f + 120.0f * p * spread;
            float dx = bx + dir * dist;
            float dy = by - 22.0f * (float)((i / 2) % 3) * p + 70.0f * p * p * (0.4f + 0.15f * (float)(i % 3));
            float sz = 7.0f * (1.0f - p) + 2.0f;
            bool hot = (i % 3 == 0);
            renderer_draw_rect(dx - sz * 0.5f, dy - sz * 0.5f, sz, sz,
                               hot ? 1.0f : 0.55f, hot ? 0.65f : 0.58f, 0.4f, 0.85f * (1.0f - p));
        }
        renderer_draw_rect(bx - 70.0f, by - 8.0f, 140.0f, 10.0f, 1.0f, 0.85f, 0.55f, 0.45f * (1.0f - p));
    }
}

// ---------------------------------------------------------------------------
// INK HYDRA rendering
// ---------------------------------------------------------------------------

static void draw_hydra(const Boss& boss) {
    const BossSpriteSet& sp = boss_sprites_get();
    float barY = boss.cameraTopY + 86.0f;
    float mx = boss.moveX;

    // Cables dropping from the gantry (pixel chain with riveted clamps).
    for (int s = -1; s <= 1; s += 2) {
        float cx = mx + (float)s * 78.0f;
        renderer_draw_rect(cx - 5.0f, boss.cameraTopY, 10.0f, barY - boss.cameraTopY - 10.0f,
                           0.10f, 0.11f, 0.15f, 1.0f);
        renderer_draw_rect(cx - 2.0f, boss.cameraTopY, 4.0f, barY - boss.cameraTopY - 10.0f,
                           0.34f, 0.38f, 0.48f, 1.0f);
        for (float cy = boss.cameraTopY + 10.0f; cy < barY - 18.0f; cy += 24.0f) {
            renderer_draw_rect(cx - 7.0f, cy, 14.0f, 8.0f, 0.05f, 0.06f, 0.09f, 1.0f);
            renderer_draw_rect(cx - 5.0f, cy + 1.0f, 10.0f, 6.0f, 0.44f, 0.48f, 0.60f, 1.0f);
            renderer_draw_rect(cx - 4.0f, cy + 1.0f, 3.0f, 2.0f, 0.70f, 0.76f, 0.90f, 1.0f);
        }
    }

    // Fat pixel hoses from the manifold to each nozzle pod.
    for (int i = 0; i < 3; i++) {
        float ax = mx + HYDRA_HEAD_OFFSETS[i] * 0.55f;
        float ay = barY + 12.0f;
        float bx = boss.headX[i];
        float by = boss.headY[i] - 6.0f;
        float cx = ax + (bx - ax) * 0.2f;
        float cy = ay + 58.0f;
        draw_pixel_hose(ax, ay, cx, cy, bx, by);
    }

    // Riveted manifold bar (pixel sprite 106x16 @2x).
    renderer_draw_rect(mx - 109.0f, barY - 19.0f, 218.0f, 38.0f, 0.05f, 0.06f, 0.09f, 1.0f);
    sprite_draw(sp.hydraManifold, mx - 106.0f, barY - 16.0f, 2.0f, false);
    float feed = 0.5f + 0.5f * std::sin(boss.age * 7.0f);
    renderer_draw_rect(mx - 6.0f, barY - 12.0f, 12.0f, 4.0f, 0.35f, 0.85f, 1.0f, 0.40f + 0.40f * feed);

    // Ink heart tank hanging under the manifold.
    float hx = boss.x;
    float hy = boss.y;
    for (int s = -1; s <= 1; s += 2) {
        renderer_draw_rect(hx + (float)s * 20.0f - 4.0f, barY + 12.0f, 8.0f,
                           (hy - 30.0f) - (barY + 12.0f), 0.05f, 0.06f, 0.09f, 1.0f);
        renderer_draw_rect(hx + (float)s * 20.0f - 1.5f, barY + 12.0f, 3.0f,
                           (hy - 30.0f) - (barY + 12.0f), 0.40f, 0.44f, 0.56f, 1.0f);
        for (float cy = barY + 22.0f; cy < hy - 34.0f; cy += 22.0f) {
            renderer_draw_rect(hx + (float)s * 20.0f - 6.0f, cy, 12.0f, 6.0f, 0.05f, 0.06f, 0.09f, 1.0f);
            renderer_draw_rect(hx + (float)s * 20.0f - 4.0f, cy + 1.0f, 8.0f, 4.0f, 0.44f, 0.48f, 0.60f, 1.0f);
        }
    }
    if (boss.weakPointExposed) {
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 8.0f);
        renderer_draw_rect(hx - 50.0f, hy - 50.0f, 100.0f, 100.0f, 1.0f, 0.3f, 0.75f, 0.10f + 0.05f * pulse);
        draw_pixel_ring(hx, hy, 40.0f + pulse * 4.0f, 6.0f, 1.0f, 0.35f, 0.8f, 0.28f);
        sprite_draw(sp.hydraTankOpen, hx - 36.0f, hy - 36.0f, 2.0f, false);
        // Swirling pixel motes orbiting the exposed heart.
        for (int s = 0; s < 2; s++) {
            float a0 = boss.age * (s ? -2.2f : 2.6f) + (float)s * 1.7f;
            for (int k = 1; k <= 5; k++) {
                float a = a0 + (float)k * 0.35f;
                float rr = 16.0f + (float)k * 5.0f;
                float x = hx + std::cos(a) * rr;
                float y = hy + std::sin(a) * rr;
                float sz = 6.0f - (float)k * 0.6f;
                renderer_draw_rect(std::floor(x / 2.0f) * 2.0f - sz * 0.5f,
                                   std::floor(y / 2.0f) * 2.0f - sz * 0.5f,
                                   sz, sz, 0.55f, 1.0f, 1.0f, 0.75f);
            }
        }
        float healthFraction = (float)boss.health / (float)boss.maxHealth;
        int cracks = (int)((1.0f - healthFraction) * 6.0f);
        for (int i = 0; i < cracks; i++) {
            float a = (float)i * 1.3f + 0.3f;
            renderer_draw_rect(hx + std::cos(a) * 32.0f - 2.0f, hy + std::sin(a) * 32.0f - 2.0f,
                               4.0f, 4.0f, 0.10f, 0.05f, 0.10f, 0.9f);
            renderer_draw_rect(hx + std::cos(a) * 46.0f - 1.5f, hy + std::sin(a) * 46.0f - 1.5f,
                               3.0f, 3.0f, 0.10f, 0.05f, 0.10f, 0.8f);
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(hx - 36.0f, hy - 36.0f, 72.0f, 72.0f, 1.0f, 1.0f, 1.0f, 0.35f);
        }
    } else {
        sprite_draw(sp.hydraTank, hx - 36.0f, hy - 36.0f, 2.0f, false);
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 9.0f);
        renderer_draw_rect(hx - 4.0f, hy - 4.0f, 8.0f, 8.0f, 1.0f, 0.2f, 0.2f, 0.25f + 0.45f * pulse);
        renderer_draw_rect(hx - 2.0f, hy - 2.0f, 4.0f, 4.0f, 1.0f, 0.6f, 0.5f, 0.5f + 0.4f * pulse);
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(hx - 36.0f, hy - 36.0f, 72.0f, 72.0f, 1.0f, 1.0f, 1.0f, 0.25f);
        }
    }

    // Nozzle pods (pixel sprite 30x30 @2x; pod centre at grid cell 15,13).
    for (int i = 0; i < 3; i++) {
        float px = boss.headX[i];
        float py = boss.headY[i];
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 10.0f + (float)i * 1.7f);
        sprite_draw(sp.hydraPod, px - 30.0f, py - 26.0f, 2.0f, false);
        float gr = boss.weakPointExposed ? 1.0f : 0.35f;
        float gg = boss.weakPointExposed ? 0.35f : 0.88f;
        float gb = boss.weakPointExposed ? 0.82f : 1.0f;
        if (boss.state == BossState::HydraBarrage) {
            float gw = 12.0f + 4.0f * pulse;
            renderer_draw_rect(px - gw * 0.5f, py + 24.0f, gw, 6.0f, gr, gg, gb, 0.25f + 0.15f * pulse);
            renderer_draw_rect(px - 4.0f, py + 25.0f, 8.0f, 4.0f, gr, gg, gb, 0.9f);
            renderer_draw_rect(px - 2.0f, py + 26.0f, 4.0f, 2.0f, 1.0f, 1.0f, 1.0f, 0.9f);
        } else {
            renderer_draw_rect(px - 2.0f, py + 25.0f, 4.0f, 4.0f, gr, gg, gb, 0.75f);
        }
        if (boss.headRecoil[i] > 0.3f) {
            float q = 1.0f - boss.headRecoil[i];
            draw_pixel_puff(px, py + 30.0f + q * 6.0f, 5.0f + q * 6.0f,
                            gr, gg, gb, 0.35f * boss.headRecoil[i]);
        }
        if (boss.state == BossState::HydraVent) {
            for (int s = 0; s < 4; s++) {
                float seed = (float)i * 3.1f + (float)s * 1.7f;
                float life = std::fmod(boss.age * (0.6f + 0.1f * (float)s) + seed, 1.0f);
                float sx = px + std::sin(seed + life * 4.0f) * 10.0f;
                float sy = py + 32.0f + life * 46.0f;
                float sr = 3.0f + life * 6.0f;
                draw_pixel_puff(std::floor(sx / 4.0f) * 4.0f, std::floor(sy / 4.0f) * 4.0f,
                                sr, 0.85f, 0.95f, 1.0f, 0.30f * (1.0f - life));
            }
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(px - 30.0f, py - 26.0f, 60.0f, 60.0f, 1.0f, 1.0f, 1.0f, 0.16f);
        }
    }
}

// ---------------------------------------------------------------------------
// THE SHREDDER rendering
// ---------------------------------------------------------------------------

static void draw_tiled_row(const SpriteTexture& tex, int texWidth, float y, float width, float scale);

static void draw_shredder(const Boss& boss) {
    const BossSpriteSet& sp = boss_sprites_get();
    float cy = boss.cameraTopY + 122.0f;
    float mx = boss.moveX;
    float railY = boss.cameraTopY + 22.0f;

    // Overhead riveted pixel rail (16x9 tiles @2x).
    draw_tiled_row(sp.shredRail, sp.shredRailWidth, railY, boss.shaftWidth, 2.0f);

    // Armoured trolley block + riveted support arms holding the carriage.
    float ty = railY + 18.0f;
    renderer_draw_rect(mx - 50.0f, ty - 1.0f, 100.0f, 22.0f, 0.05f, 0.06f, 0.09f, 1.0f);
    sprite_draw(sp.shredTrolley, mx - 48.0f, ty, 2.0f, false);
    renderer_draw_rect(mx - 30.0f, ty + 14.0f, 12.0f, cy - 36.0f - (ty + 14.0f), 0.10f, 0.11f, 0.15f, 1.0f);
    renderer_draw_rect(mx + 18.0f, ty + 14.0f, 12.0f, cy - 36.0f - (ty + 14.0f), 0.10f, 0.11f, 0.15f, 1.0f);
    renderer_draw_rect(mx - 27.0f, ty + 14.0f, 4.0f, cy - 36.0f - (ty + 14.0f), 0.45f, 0.50f, 0.64f, 0.9f);
    renderer_draw_rect(mx + 21.0f, ty + 14.0f, 4.0f, cy - 36.0f - (ty + 14.0f), 0.45f, 0.50f, 0.64f, 0.9f);
    for (int side = -1; side <= 1; side += 2) {
        float sx = mx + (float)side * 24.0f;
        for (float ay = ty + 24.0f; ay < cy - 40.0f; ay += 28.0f) {
            renderer_draw_rect(sx - 8.0f, ay, 16.0f, 6.0f, 0.05f, 0.06f, 0.09f, 1.0f);
            renderer_draw_rect(sx - 6.0f, ay + 1.0f, 12.0f, 4.0f, 0.44f, 0.48f, 0.60f, 1.0f);
            renderer_draw_rect(sx - 5.0f, ay + 1.0f, 3.0f, 2.0f, 0.70f, 0.76f, 0.90f, 1.0f);
        }
    }

    // Cutting beams (drawn first so the blades sit over their origin).
    float beamTop = cy + 18.0f;
    float beamBottom = boss.cameraTopY + 960.0f;
    if (boss.beamCharge > 0.0f) {
        float c = boss.beamCharge;
        for (int i = 0; i < 2; i++) {
            float bx = boss.beamX[i];
            if (boss.beamActive > 0.0f) {
                float flick = 0.85f + 0.15f * std::sin(boss.age * 40.0f + (float)i);
                renderer_draw_rect(bx - 16.0f, beamTop, 32.0f, beamBottom - beamTop,
                                   1.0f, 0.25f, 0.15f, 0.22f * flick);
                renderer_draw_rect(bx - 8.0f, beamTop, 16.0f, beamBottom - beamTop,
                                   1.0f, 0.55f, 0.30f, 0.75f * flick);
                renderer_draw_rect(bx - 3.0f, beamTop, 6.0f, beamBottom - beamTop,
                                   1.0f, 0.95f, 0.80f, 0.95f * flick);
                for (int spark = 0; spark < 6; spark++) {
                    float sy = boss.cameraTopY + 190.0f + (float)spark * 100.0f +
                               std::fmod(boss.age * 180.0f + (float)spark * 47.0f, 100.0f);
                    renderer_draw_rect(bx - 12.0f + (float)((spark * 13) % 22), sy, 3.0f, 3.0f,
                                       1.0f, 0.9f, 0.5f, 0.9f);
                }
            } else {
                for (float y = beamTop; y < beamTop + 560.0f; y += 26.0f) {
                    float al = (0.25f + 0.55f * c) *
                               (0.6f + 0.4f * std::sin(boss.age * 30.0f + y * 0.1f));
                    renderer_draw_rect(bx - 2.0f, y, 4.0f, 14.0f, 1.0f, 0.25f, 0.2f, al);
                }
                renderer_draw_rect(bx - 13.0f, beamTop, 26.0f, 520.0f,
                                   1.0f, 0.15f, 0.15f, 0.05f + 0.08f * c);
            }
        }
    }

    // Twin counter-rotating pixel saw blades (54x54 source, rotated, @2x).
    for (int i = 0; i < 2; i++) {
        float bx = boss.bladeX[i];
        float by = boss.bladeY[i];
        float spin = boss.spinAngle * (i == 0 ? 1.0f : -1.0f);
        sprite_draw_rotated(sp.shredBlade, bx, by, 2.0f, spin, false);
    }

    // Carriage housing (pixel sprite 70x38 @2x = 140x76).
    renderer_draw_rect(mx - 73.0f, cy - 41.0f, 146.0f, 82.0f, 0.05f, 0.06f, 0.09f, 1.0f);
    sprite_draw(sp.shredCarriage, mx - 70.0f, cy - 38.0f, 2.0f, false);

    // Motor core (weak point) between the blades (34x28 sprite @2x).
    if (boss.weakPointExposed) {
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 9.0f);
        draw_pixel_ring(mx, cy, 40.0f + 4.0f * pulse, 8.0f, 1.0f, 0.5f, 0.15f, 0.18f + 0.06f * pulse);
        draw_pixel_ring(mx, cy, 33.0f, 6.0f, 1.0f, 0.55f, 0.2f, 0.28f);
        sprite_draw(sp.shredCoreOpen, mx - 34.0f, cy - 28.0f, 2.0f, false);
        // Chunky rotating heat vanes over the molten core.
        for (int k = 0; k < 3; k++) {
            float a = boss.spinAngle * 2.0f + (float)k * 2.094f;
            for (float d = 10.0f; d <= 20.0f; d += 5.0f) {
                float vx = mx + std::cos(a) * d;
                float vy = cy - 1.0f + std::sin(a) * d;
                float s = 6.0f - d * 0.12f;
                renderer_draw_rect(std::floor(vx / 2.0f) * 2.0f - s * 0.5f,
                                   std::floor(vy / 2.0f) * 2.0f - s * 0.5f,
                                   s, s, 0.45f, 0.1f, 0.05f, 0.8f);
            }
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(mx - 34.0f, cy - 28.0f, 68.0f, 56.0f, 1.0f, 0.95f, 0.85f, 0.38f);
        }
        float healthFraction = (float)boss.health / (float)boss.maxHealth;
        int cracks = (int)((1.0f - healthFraction) * 7.0f);
        for (int i = 0; i < cracks; i++) {
            float a = (float)i * 1.1f + 0.3f;
            renderer_draw_rect(mx + std::cos(a) * 48.0f - 2.0f, cy + std::sin(a) * 32.0f - 2.0f,
                               4.0f, 4.0f, 0.9f, 0.45f, 0.15f, 0.9f);
        }
        for (int e = 0; e < 5; e++) {
            float life = std::fmod(boss.age * (0.8f + 0.15f * (float)e) + (float)e * 1.9f, 1.0f);
            float ex = mx - 34.0f + (float)((e * 29) % 70);
            float ey = cy - 34.0f - life * 40.0f;
            renderer_draw_rect(ex, ey, 3.0f, 3.0f, 1.0f, 0.72f, 0.30f, 0.85f * (1.0f - life));
        }
    } else {
        renderer_draw_rect(mx - 37.0f, cy - 31.0f, 74.0f, 62.0f, 0.05f, 0.06f, 0.09f, 1.0f);
        sprite_draw(sp.shredCore, mx - 34.0f, cy - 28.0f, 2.0f, false);
        float pulse = 0.5f + 0.5f * std::sin(boss.age * 7.0f);
        renderer_draw_rect(mx - 10.0f, cy - 3.0f, 20.0f, 6.0f, 1.0f, 0.3f, 0.15f, 0.4f + 0.4f * pulse);
        renderer_draw_rect(mx - 6.0f, cy - 1.0f, 12.0f, 2.0f, 1.0f, 0.75f, 0.4f, 0.5f + 0.4f * pulse);
    }
}

// ---------------------------------------------------------------------------
// Pixel-art machine helpers (shared by the three print-head bosses)
// ---------------------------------------------------------------------------

static void draw_tiled_row(const SpriteTexture& tex, int texWidth, float y, float width, float scale) {
    float tileW = (float)texWidth * scale;
    for (float x = 0.0f; x < width; x += tileW) {
        sprite_draw(tex, x, y, scale, false);
    }
}

static void draw_sprite_centered(const SpriteTexture& tex, float cx, float cy, float scale, bool flip) {
    sprite_draw(tex, cx - (float)tex.width * scale * 0.5f, cy - (float)tex.height * scale * 0.5f,
                scale, flip);
}

static void draw_link_run(const SpriteTexture& link, int linkHeight,
                          float x1, float y1, float x2, float y2, float scale);

// Overhead riveted gantry rail with two bolted bogies, a hazard-striped
// cross-beam, twin hanger rods and a spreader beam carrying the print-head
// carriage like a heavy rail hoist (THE LASER POINTER).
static void draw_rail_hoist(const Boss& boss, float centerX, float spreaderY) {
    const BossSpriteSet& sp = sprites();
    float top = boss.cameraTopY + 22.0f;
    draw_tiled_row(sp.gantryTile, sp.gantryTileWidth, top, boss.shaftWidth, 2.0f);
    float trolleyY = top + (float)sp.gantryTileHeight * 2.0f - 8.0f;
    sprite_draw(sp.trolley, centerX - 56.0f - (float)sp.trolleyWidth, trolleyY, 2.0f, false);
    sprite_draw(sp.trolley, centerX + 56.0f - (float)sp.trolleyWidth, trolleyY, 2.0f, false);
    float bridgeTop = trolleyY + (float)sp.trolleyHeight * 2.0f - 6.0f;
    draw_sprite_centered(sp.bridge, centerX, bridgeTop + (float)sp.bridgeHeight, 2.0f, false);
    float bridgeBottom = bridgeTop + (float)sp.bridgeHeight * 2.0f;
    draw_link_run(sp.rod, sp.rodHeight, centerX - 24.0f, bridgeBottom - 4.0f, centerX - 24.0f, spreaderY, 2.0f);
    draw_link_run(sp.rod, sp.rodHeight, centerX + 24.0f, bridgeBottom - 4.0f, centerX + 24.0f, spreaderY, 2.0f);
    draw_sprite_centered(sp.spreader, centerX, spreaderY, 2.0f, false);
}

// Draws rotated pixel links end-to-end along a straight run from (x1,y1) to (x2,y2).
static void draw_link_run(const SpriteTexture& link, int linkHeight,
                          float x1, float y1, float x2, float y2, float scale) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float ux = dx / len;
    float uy = dy / len;
    float linkLen = (float)linkHeight * scale;
    int count = (int)(len / linkLen + 0.5f);
    if (count < 1) count = 1;
    float step = len / (float)count;
    float angle = std::atan2(-ux, uy);
    for (int i = 0; i < count; i++) {
        float d = ((float)i + 0.5f) * step;
        sprite_draw_rotated(link, x1 + ux * d, y1 + uy * d, scale, angle, false);
    }
}

// ---------------------------------------------------------------------------
// THE LASER POINTER rendering (a rail hoist carriage carrying the print-head)
// ---------------------------------------------------------------------------

static void draw_leviathan(const Boss& boss) {
    const BossSpriteSet& sp = sprites();
    float hx = boss.moveX;
    float headTop = boss.y - 38.0f; // boss.y is the emitter lens; the carriage hangs above it
    bool exposing = (boss.state == BossState::LeviathanExpose);

    draw_rail_hoist(boss, hx, headTop);

    // Laser-pointer print head carriage (the head that lays down the platforms).
    sprite_draw(sp.pointerHead, hx - (float)sp.pointerHeadWidth,
                headTop, 2.0f, false);

    float nx = boss.x;
    float ny = boss.y;
    float pulse = 0.5f + 0.5f * std::sin(boss.age * (exposing ? 9.0f : 4.0f));

    // ---- Laser beam / red pointer sight (drawn over the carriage) ----
    if (!exposing) {
        float ox = boss.pressFromX;
        float oy = boss.pressFromY;
        if (boss.beamActive > 0.5f) {
            float dx = boss.pressX - ox;
            float dy = boss.pressY - oy;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1.0f) { dx = 0.0f; dy = 1.0f; len = 1.0f; }
            float ex = ox + dx / len * 1500.0f;
            float ey = oy + dy / len * 1500.0f;
            float flick = 0.85f + 0.15f * std::sin(boss.age * 70.0f);
            renderer_draw_line(ox, oy, ex, ey, 30.0f, 1.0f, 0.18f, 0.12f, 0.30f);
            renderer_draw_line(ox, oy, ex, ey, 18.0f, 1.0f, 0.32f, 0.16f, 0.62f * flick);
            renderer_draw_line(ox, oy, ex, ey, 10.0f, 1.0f, 0.62f, 0.26f, 0.85f);
            renderer_draw_line(ox, oy, ex, ey, 5.0f, 1.0f, 0.96f, 0.80f, 0.95f);
            renderer_draw_circle(ox, oy, 26.0f + 5.0f * pulse, 1.0f, 0.45f, 0.25f, 0.55f);
            renderer_draw_circle(ox, oy, 14.0f, 1.0f, 0.78f, 0.45f, 0.85f);
            renderer_draw_circle(ox, oy, 7.0f, 1.0f, 0.98f, 0.85f, 0.95f);
            renderer_draw_circle(boss.pressX, boss.pressY, 20.0f, 1.0f, 0.50f, 0.25f, 0.60f);
            renderer_draw_circle(boss.pressX, boss.pressY, 10.0f, 1.0f, 0.85f, 0.50f, 0.90f);
        } else if (boss.beamCharge > 0.0f) {
            // Telegraph: thin red pointer sight chasing the player, with a dot.
            float dx = boss.pressX - ox;
            float dy = boss.pressY - oy;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1.0f) { dx = 0.0f; dy = 1.0f; len = 1.0f; }
            float ex = ox + dx / len * 1500.0f;
            float ey = oy + dy / len * 1500.0f;
            float blink = (boss.beamCharge > 0.72f) ? (0.55f + 0.45f * std::sin(boss.age * 46.0f)) : 1.0f;
            renderer_draw_line(ox, oy, ex, ey, 5.0f, 1.0f, 0.20f, 0.12f, 0.16f + 0.10f * blink);
            renderer_draw_line(ox, oy, ex, ey, 2.0f, 1.0f, 0.36f, 0.22f, 0.55f + 0.40f * blink);
            renderer_draw_line(ox, oy, boss.pressX, boss.pressY, 3.0f, 1.0f, 0.42f, 0.20f, 0.80f * blink);
            float dotR = 7.0f + 3.0f * boss.beamCharge;
            renderer_draw_circle(boss.pressX, boss.pressY, dotR, 1.0f, 0.30f, 0.20f, 0.40f * blink);
            renderer_draw_circle(boss.pressX, boss.pressY, dotR * 0.55f, 1.0f, 0.80f, 0.45f, 0.95f * blink);
            renderer_draw_circle(ox, oy, 6.0f + 3.0f * pulse, 1.0f, 0.45f, 0.25f, 0.45f + 0.35f * boss.beamCharge);
            renderer_draw_circle(ox, oy, 3.0f, 1.0f, 0.95f, 0.75f, 0.90f);
        } else {
            renderer_draw_circle(ox, oy, 4.0f, 1.0f, 0.30f, 0.20f, 0.35f + 0.20f * pulse);
            renderer_draw_circle(ox, oy, 2.0f, 1.0f, 0.80f, 0.45f, 0.70f + 0.25f * pulse);
        }
    }

    // ---- Emitter lens (weak point when the iris opens) ----
    if (exposing) {
        renderer_draw_circle(nx, ny, 44.0f + pulse * 5.0f, 1.0f, 0.45f, 0.20f, 0.14f + 0.07f * pulse);
        renderer_draw_circle(nx, ny, 30.0f, 1.0f, 0.55f, 0.24f, 0.20f);
        // Iris aperture blades around the lens.
        for (int k = 0; k < 12; k++) {
            float a = (float)k * TAU_F / 12.0f + 0.1f * std::sin(boss.age * 2.0f);
            float b1x = nx + std::cos(a - 0.16f) * 31.0f;
            float b1y = ny + std::sin(a - 0.16f) * 31.0f;
            float b2x = nx + std::cos(a + 0.16f) * 31.0f;
            float b2y = ny + std::sin(a + 0.16f) * 31.0f;
            float tipX = nx + std::cos(a) * 13.0f;
            float tipY = ny + std::sin(a) * 13.0f;
            renderer_draw_triangle(b1x, b1y, b2x, b2y, tipX, tipY, 0.80f, 0.86f, 0.97f, 1.0f);
            float sx = 0.72f;
            renderer_draw_triangle(nx + (b1x - nx) * sx, ny + (b1y - ny) * sx,
                                   nx + (b2x - nx) * sx, ny + (b2y - ny) * sx,
                                   nx + (tipX - nx) * sx, ny + (tipY - ny) * sx,
                                   0.58f, 0.63f, 0.76f, 1.0f);
        }
        // White-hot laser core.
        renderer_draw_circle(nx, ny, 14.0f, 0.50f, 0.10f, 0.06f, 1.0f);
        renderer_draw_circle(nx, ny, 10.5f, 1.0f, 0.45f, 0.20f, 1.0f);
        renderer_draw_circle(nx - 2.0f, ny - 2.0f, 6.0f, 1.0f, 0.88f, 0.62f, 0.95f);
        renderer_draw_circle(nx - 4.0f, ny - 4.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.95f);
        for (int s = 0; s < 2; s++) {
            float a0 = boss.age * (s ? -2.2f : 2.6f) + (float)s * 1.7f;
            float prevX = nx;
            float prevY = ny;
            for (int k = 1; k <= 5; k++) {
                float a = a0 + (float)k * 0.35f;
                float rr = 7.0f + (float)k * 2.0f;
                float x = nx + std::cos(a) * rr;
                float y = ny + std::sin(a) * rr;
                if (k > 1) renderer_draw_line(prevX, prevY, x, y, 3.0f, 1.0f, 0.55f, 0.30f, 0.7f);
                prevX = x;
                prevY = y;
            }
        }
        float healthFraction = (float)boss.health / (float)boss.maxHealth;
        int cracks = (int)((1.0f - healthFraction) * 6.0f);
        for (int i = 0; i < cracks; i++) {
            float a = (float)i * 1.15f + 0.4f;
            renderer_draw_rect(nx + std::cos(a) * 15.0f - 2.0f, ny + std::sin(a) * 15.0f - 2.0f,
                               4.0f, 4.0f, 0.16f, 0.04f, 0.04f, 0.9f);
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_circle(nx, ny, 22.0f, 1.0f, 1.0f, 1.0f, 0.55f);
        }
    } else {
        // Shuttered lens with a dim red pilot light behind the iris.
        renderer_draw_circle(nx, ny, 8.0f, 1.0f, 0.28f, 0.12f, 0.20f + 0.18f * pulse);
        renderer_draw_circle(nx, ny, 4.0f, 1.0f, 0.85f, 0.35f, 0.40f + 0.35f * pulse);
        // Iris shutter bars (the horizontal bars part as the pointer charges).
        if (boss.beamCharge > 0.0f) {
            float open = boss.beamCharge * 10.0f;
            renderer_draw_rect(nx - 12.0f + open, ny - 2.0f, 24.0f - open * 2.0f, 4.0f,
                               0.16f, 0.12f, 0.14f, 0.95f);
        }
        renderer_draw_rect(nx - 2.0f, ny - 12.0f, 4.0f, 7.0f, 0.16f, 0.12f, 0.14f, 0.95f);
        renderer_draw_rect(nx - 2.0f, ny + 5.0f, 4.0f, 7.0f, 0.16f, 0.12f, 0.14f, 0.95f);
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(hx - 58.0f, headTop, 116.0f, 84.0f, 1.0f, 0.95f, 0.85f, 0.25f);
        }
    }
}

// ---------------------------------------------------------------------------
// THE SHEAR ARM rendering (a ceiling-bolted hydraulic arm with a cutter head)
// ---------------------------------------------------------------------------

// THE MORTAR POD rendering (a ceiling-rail hoist carrying a hanging grenade turret pod)
static void draw_angler(const Boss& boss) {
    const BossSpriteSet& sp = sprites();
    bool exposing = (boss.state == BossState::AnglerLure);
    float mx = boss.moveX;
    float bodyY = boss.bodyCenterY + 4.0f;
    float top = boss.cameraTopY + 22.0f;

    // Ceiling gantry rail + trolley hoist.
    draw_tiled_row(sp.gantryTile, sp.gantryTileWidth, top, boss.shaftWidth, 2.0f);
    float trolleyY = top + (float)sp.gantryTileHeight * 2.0f - 8.0f;
    draw_sprite_centered(sp.trolley, mx, trolleyY + (float)sp.trolleyHeight, 2.0f, false);
    float mastTop = trolleyY + (float)sp.trolleyHeight * 2.0f - 2.0f;
    float podTop = bodyY - 60.0f; // mortar pod 56x60 centred at (mx, bodyY)

    // Vertical column mast dropping from the trolley to the swivel.
    draw_link_run(sp.columnTile, sp.columnTileHeight, mx, mastTop, mx, podTop + 8.0f, 2.0f);
    draw_sprite_centered(sp.joint, mx, podTop + 6.0f, 2.0f, false);
    sprite_draw(sp.mortarPod, mx - (float)sp.mortarPodWidth, podTop, 2.0f, false);

    float nx = boss.x;
    float ny = boss.y;
    float pulse = 0.5f + 0.5f * std::sin(boss.age * (exposing ? 9.0f : 4.0f));

    // Heated muzzle glow under the mortar barrel.
    if (!exposing) {
        renderer_draw_circle(mx, bodyY + 48.0f, 6.0f + 2.0f * pulse, 1.0f, 0.66f, 0.28f, 0.35f + 0.25f * pulse);
        renderer_draw_circle(mx, bodyY + 48.0f, 3.0f, 1.0f, 0.88f, 0.55f, 0.55f + 0.35f * pulse);
    }

    // ---- Core hatch (weak point when the shutter opens) ----
    if (exposing) {
        renderer_draw_circle(nx, ny, 44.0f + pulse * 5.0f, 1.0f, 0.55f, 0.22f, 0.14f + 0.07f * pulse);
        renderer_draw_circle(nx, ny, 30.0f, 1.0f, 0.62f, 0.26f, 0.20f);
        // Rotating shield petals around the hatch.
        for (int k = 0; k < 10; k++) {
            float a = (float)k * TAU_F / 10.0f + 0.1f * std::sin(boss.age * 2.0f);
            float b1x = nx + std::cos(a - 0.17f) * 31.0f;
            float b1y = ny + std::sin(a - 0.17f) * 31.0f;
            float b2x = nx + std::cos(a + 0.17f) * 31.0f;
            float b2y = ny + std::sin(a + 0.17f) * 31.0f;
            float tipX = nx + std::cos(a) * 14.0f;
            float tipY = ny + std::sin(a) * 14.0f;
            renderer_draw_triangle(b1x, b1y, b2x, b2y, tipX, tipY, 0.80f, 0.86f, 0.97f, 1.0f);
            float sx = 0.72f;
            renderer_draw_triangle(nx + (b1x - nx) * sx, ny + (b1y - ny) * sx,
                                   nx + (b2x - nx) * sx, ny + (b2y - ny) * sx,
                                   nx + (tipX - nx) * sx, ny + (tipY - ny) * sx,
                                   0.58f, 0.63f, 0.76f, 1.0f);
        }
        // Glowing hot core.
        renderer_draw_circle(nx, ny, 14.0f, 0.55f, 0.16f, 0.05f, 1.0f);
        renderer_draw_circle(nx, ny, 10.5f, 1.0f, 0.58f, 0.22f, 1.0f);
        renderer_draw_circle(nx - 2.0f, ny - 2.0f, 6.0f, 1.0f, 0.92f, 0.65f, 0.95f);
        renderer_draw_circle(nx - 4.0f, ny - 4.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.95f);
        for (int s = 0; s < 2; s++) {
            float a0 = boss.age * (s ? -2.2f : 2.6f) + (float)s * 1.7f;
            float prevX = nx;
            float prevY = ny;
            for (int k = 1; k <= 5; k++) {
                float a = a0 + (float)k * 0.35f;
                float rr = 7.0f + (float)k * 2.0f;
                float x = nx + std::cos(a) * rr;
                float y = ny + std::sin(a) * rr;
                if (k > 1) renderer_draw_line(prevX, prevY, x, y, 3.0f, 1.0f, 0.70f, 0.42f, 0.7f);
                prevX = x;
                prevY = y;
            }
        }
        float healthFraction = (float)boss.health / (float)boss.maxHealth;
        int cracks = (int)((1.0f - healthFraction) * 6.0f);
        for (int i = 0; i < cracks; i++) {
            float a = (float)i * 1.15f + 0.4f;
            renderer_draw_rect(nx + std::cos(a) * 15.0f - 2.0f, ny + std::sin(a) * 15.0f - 2.0f,
                               4.0f, 4.0f, 0.16f, 0.06f, 0.03f, 0.9f);
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_circle(nx, ny, 22.0f, 1.0f, 1.0f, 1.0f, 0.55f);
        }
    } else {
        renderer_draw_circle(nx, ny, 7.0f, 1.0f, 0.55f, 0.22f, 0.22f + 0.20f * pulse);
        renderer_draw_circle(nx, ny, 3.5f, 1.0f, 0.95f, 0.55f, 0.45f + 0.35f * pulse);
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(mx - 56.0f, podTop, 112.0f, 120.0f, 1.0f, 0.95f, 0.85f, 0.25f);
        }
    }
}

// THE BORG CUBE rendering (a dark assimilation cube clamped to the ceiling gantry rail)
static void draw_jelly(const Boss& boss) {
    const BossSpriteSet& sp = sprites();
    bool exposing = (boss.state == BossState::JellyExpose);
    float mx = boss.moveX;
    float bodyY = boss.bodyCenterY;
    float cubeTop = bodyY - 52.0f; // borg cube 56x52 centred at (mx, bodyY)
    float top = boss.cameraTopY + 22.0f;

    // Ceiling gantry rail with two bogie clamps carrying the cube.
    draw_tiled_row(sp.gantryTile, sp.gantryTileWidth, top, boss.shaftWidth, 2.0f);
    float trolleyY = top + (float)sp.gantryTileHeight * 2.0f - 8.0f;
    draw_sprite_centered(sp.trolley, mx - 32.0f, trolleyY + (float)sp.trolleyHeight, 2.0f, false);
    draw_sprite_centered(sp.trolley, mx + 32.0f, trolleyY + (float)sp.trolleyHeight, 2.0f, false);
    sprite_draw(sp.borgCube, mx - (float)sp.borgCubeWidth, cubeTop, 2.0f, false);

    float nx = boss.x;
    float ny = boss.y;
    float pulse = 0.5f + 0.5f * std::sin(boss.age * (exposing ? 9.0f : 4.0f));

    // Solder drips falling from the dangling cables under the cube.
    for (int k = 0; k < 2; k++) {
        float life = std::fmod(boss.age * 1.3f + (float)k * 0.43f, 1.0f);
        float dx = mx + (k == 0 ? -14.0f : 14.0f);
        renderer_draw_rect(dx - 2.0f, cubeTop + 102.0f + life * 30.0f, 4.0f, 4.0f,
                           0.55f, 1.0f, 0.55f, 0.85f * (1.0f - life));
    }

    // ---- Core alcove (weak point when it opens) ----
    if (exposing) {
        renderer_draw_circle(nx, ny, 84.0f + pulse * 5.0f, 0.30f, 0.95f, 0.42f, 0.07f + 0.03f * pulse);
        renderer_draw_circle(nx, ny, 40.0f + pulse * 3.0f, 0.38f, 0.98f, 0.48f, 0.15f + 0.05f * pulse);
        renderer_draw_circle(nx, ny, 26.0f, 0.55f, 1.0f, 0.58f, 0.20f);
        // Six charging spokes.
        for (int k = 0; k < 6; k++) {
            float a = boss.age * 2.6f + (float)k * TAU_F / 6.0f;
            renderer_draw_line(nx + std::cos(a) * 14.0f, ny + std::sin(a) * 14.0f,
                               nx + std::cos(a) * 26.0f, ny + std::sin(a) * 26.0f,
                               3.0f, 0.55f, 1.0f, 0.58f, 0.85f);
        }
        // Reactor core.
        renderer_draw_circle(nx, ny, 14.0f, 0.06f, 0.26f, 0.10f, 1.0f);
        renderer_draw_circle(nx, ny, 11.5f, 0.42f, 1.0f, 0.52f, 1.0f);
        renderer_draw_circle(nx - 2.0f, ny - 2.0f, 7.0f, 0.80f, 1.0f, 0.82f, 0.95f);
        renderer_draw_circle(nx - 4.0f, ny - 4.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.95f);
        for (int s = 0; s < 2; s++) {
            float a0 = boss.age * (s ? -2.4f : 2.8f) + (float)s * 1.9f;
            float prevX = nx;
            float prevY = ny;
            for (int k = 1; k <= 5; k++) {
                float a = a0 + (float)k * 0.35f;
                float rr = 7.0f + (float)k * 2.6f;
                float x = nx + std::cos(a) * rr;
                float y = ny + std::sin(a) * rr;
                if (k > 1) renderer_draw_line(prevX, prevY, x, y, 3.0f, 0.55f, 1.0f, 0.60f, 0.7f);
                prevX = x;
                prevY = y;
            }
        }
        float healthFraction = (float)boss.health / (float)boss.maxHealth;
        int cracks = (int)((1.0f - healthFraction) * 6.0f);
        for (int i = 0; i < cracks; i++) {
            float a = (float)i * 1.15f + 0.3f;
            renderer_draw_rect(nx + std::cos(a) * 30.0f - 2.0f, ny + std::sin(a) * 16.0f - 2.0f,
                               4.0f, 4.0f, 0.06f, 0.22f, 0.08f, 0.9f);
        }
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_circle(nx, ny, 18.0f, 1.0f, 1.0f, 1.0f, 0.55f);
        }
    } else {
        renderer_draw_circle(nx, ny, 9.0f, 0.42f, 1.0f, 0.52f, 0.24f + 0.20f * pulse);
        renderer_draw_circle(nx, ny, 5.0f, 0.75f, 1.0f, 0.72f, 0.45f + 0.35f * pulse);
        if (boss.hitFlashTimer > 0.0f) {
            renderer_draw_rect(mx - 56.0f, cubeTop, 112.0f, 104.0f, 1.0f, 1.0f, 1.0f, 0.22f);
        }
    }
}

// ---------------------------------------------------------------------------
// Public draw entry points
// ---------------------------------------------------------------------------

void boss_draw_fx(const Boss& boss) {
    for (int i = 0; i < MAX_BOSS_FX; i++) {
        const BossFxParticle& p = boss.fx[i];
        if (p.life <= 0.0f) continue;
        float ratio = p.maxLife > 0.0f ? p.life / p.maxLife : 0.0f;
        float s = p.size * (0.45f + 0.55f * ratio);
        if (s < 2.0f) s = 2.0f;
        float alpha = ratio > 1.0f ? 1.0f : ratio;
        renderer_draw_rect(p.x - s * 0.5f, p.y - s * 0.5f, s, s, p.r, p.g, p.b, alpha);
        if (s >= 4.0f) {
            float c = s * 0.42f;
            renderer_draw_rect(p.x - c * 0.5f, p.y - c * 0.5f, c, c,
                               1.0f, 1.0f, 1.0f, alpha * 0.55f);
        }
    }
}

void boss_draw(const Boss& boss) {
    switch (boss.type) {
        case BossType::Embosser: draw_embosser(boss); break;
        case BossType::InkHydra: draw_hydra(boss); break;
        case BossType::Shredder: draw_shredder(boss); break;
        case BossType::VoidLeviathan: draw_leviathan(boss); break;
        case BossType::VoidAngler: draw_angler(boss); break;
        case BossType::NebulaJelly: draw_jelly(boss); break;
        default: break;
    }
}

void boss_draw_shots(const Boss& boss) {
    for (int i = 0; i < MAX_BOSS_SHOTS; i++) {
        const BossShot& s = boss.shots[i];
        if (!s.active) continue;
        if (s.type == BossShotType::InkOrb) {
            if (boss.type == BossType::InkHydra || boss.type == BossType::Embosser) {
                // Chunky 8x8 pixel ink blob (2 px per cell), tinted by shot color.
                static const char* ORB[8] = {
                    "..####..",
                    ".#bbbb#.",
                    "#bllllb#",
                    "#blwwlb#",
                    "#blwwlb#",
                    "#bllllb#",
                    ".#bbbb#.",
                    "..####..",
                };
                float lr = s.r * 0.35f + 0.65f;
                float lg = s.g * 0.35f + 0.65f;
                float lb = s.b * 0.35f + 0.65f;
                float tx = s.x - s.velocityX * 0.014f - 4.0f;
                float ty = s.y - s.velocityY * 0.014f - 4.0f;
                renderer_draw_rect(tx, ty, 8.0f, 8.0f, s.r, s.g, s.b, 0.45f);
                renderer_draw_rect(s.x - 13.0f, s.y - 13.0f, 26.0f, 26.0f, s.r, s.g, s.b, 0.12f);
                for (int row = 0; row < 8; row++) {
                    for (int col = 0; col < 8; col++) {
                        float cr, cg, cb, ca;
                        switch (ORB[row][col]) {
                            case '#': cr = 0.06f; cg = 0.06f; cb = 0.10f; ca = 1.0f; break;
                            case 'b': cr = s.r; cg = s.g; cb = s.b; ca = 1.0f; break;
                            case 'l': cr = lr; cg = lg; cb = lb; ca = 1.0f; break;
                            case 'w': cr = 1.0f; cg = 1.0f; cb = 1.0f; ca = 0.90f; break;
                            default: continue;
                        }
                        renderer_draw_rect(s.x - 8.0f + (float)col * 2.0f, s.y - 8.0f + (float)row * 2.0f,
                                           2.0f, 2.0f, cr, cg, cb, ca);
                    }
                }
            } else {
                renderer_draw_circle(s.x, s.y, s.radius + 5.0f, s.r, s.g, s.b, 0.20f);
                renderer_draw_circle(s.x, s.y, s.radius + 1.5f, 0.06f, 0.06f, 0.10f, 1.0f);
                renderer_draw_circle(s.x, s.y, s.radius, s.r, s.g, s.b, 1.0f);
                renderer_draw_circle(s.x - s.radius * 0.3f, s.y - s.radius * 0.3f,
                                     s.radius * 0.42f, 1.0f, 1.0f, 1.0f, 0.85f);
                renderer_draw_circle(s.x - s.velocityX * 0.012f, s.y - s.velocityY * 0.012f,
                                     s.radius * 0.45f, s.r, s.g, s.b, 0.55f);
            }
        } else if (s.type == BossShotType::Grenade) {
            float R = s.radius;
            float blink = 0.5f + 0.5f * std::sin(boss.age * 16.0f);
            renderer_draw_circle(s.x, s.y, R + 6.0f, s.r, s.g, s.b, 0.16f + 0.10f * blink);
            renderer_draw_circle(s.x, s.y, R + 2.0f, 0.05f, 0.06f, 0.09f, 1.0f);
            renderer_draw_circle(s.x, s.y, R, 0.34f, 0.37f, 0.46f, 1.0f);
            renderer_draw_circle(s.x, s.y, R * 0.72f, s.r, s.g, s.b, 1.0f);
            renderer_draw_circle(s.x, s.y, R * 0.36f, 0.10f, 0.10f, 0.14f, 1.0f);
            renderer_draw_circle(s.x - R * 0.4f, s.y - R * 0.4f, R * 0.22f, 1.0f, 1.0f, 1.0f, 0.8f);
            renderer_draw_circle(s.x, s.y - R - 3.0f, 2.0f + 1.5f * blink, 1.0f, 0.85f, 0.40f, 0.5f + 0.5f * blink);
        } else {
            // Flying saw blade: rotated 10x10 pixel sprite @2x.
            const BossSpriteSet& sp = boss_sprites_get();
            renderer_draw_rect(s.x - s.radius - 2.0f, s.y - s.radius - 2.0f,
                               (s.radius + 2.0f) * 2.0f, (s.radius + 2.0f) * 2.0f,
                               s.r, s.g, s.b, 0.10f);
            sprite_draw_rotated(sp.shredShot, s.x, s.y, 2.0f, s.spin, false);
        }
    }
}
