#pragma once

static const int MAX_BULLETS = 64;

enum class BulletUpgrade : int {
    None,       // plain bullet (enemy bullets, legacy)
    Spread,     // fires a three-round cone
    Piercing,   // passes through several enemies
    Bouncing,   // ricochets off solid platforms
    Explosive,  // detonates on enemy contact for splash damage
    Count,      // sentinel for cycling, not a real upgrade
};

inline BulletUpgrade bullet_upgrade_next(BulletUpgrade current) {
    int next = (int)current + 1;
    if (current == BulletUpgrade::None || next >= (int)BulletUpgrade::Count) next = (int)BulletUpgrade::Spread;
    return (BulletUpgrade)next;
}

inline const char* bullet_upgrade_name(BulletUpgrade upgrade) {
    switch (upgrade) {
        case BulletUpgrade::Spread:    return "SPREAD";
        case BulletUpgrade::Piercing:  return "PIERCING";
        case BulletUpgrade::Bouncing:  return "BOUNCING";
        case BulletUpgrade::Explosive: return "EXPLOSIVE";
        default:                       return "BASIC";
    }
}

inline const char* bullet_upgrade_description(BulletUpgrade upgrade) {
    switch (upgrade) {
        case BulletUpgrade::Spread:    return "3-ROUND CONE";
        case BulletUpgrade::Piercing:  return "PASSES 3 FOES";
        case BulletUpgrade::Bouncing:  return "RICOCHETS";
        case BulletUpgrade::Explosive: return "SPLASH DAMAGE";
        default:                       return "";
    }
}

struct Bullet {
    float x, y;
    float velocityX, velocityY;
    float lifetime; // seconds remaining
    bool active;
    BulletUpgrade upgrade;
    int damage;
    int pierceLeft;          // Piercing: enemies it can still pass through
    int bouncesLeft;         // Bouncing: platform bounces remaining
    unsigned int hitMask;    // bit i set once enemy i has been damaged by this bullet
};

struct BulletSystem {
    Bullet bullets[MAX_BULLETS];
};

BulletSystem bullet_system_create();

void bullet_system_spawn(BulletSystem& system, float x, float y, float velocityX, float velocityY,
                          BulletUpgrade upgrade = BulletUpgrade::None, int damage = 10);

// Moves bullets; bouncing bullets reflect off solid platforms. Pass nullptr /
// 0 for platformCount when no platform interaction is wanted (enemy bullets).
void bullet_system_update(BulletSystem& system, const struct Platform* platforms, int platformCount,
                          float deltaTime);
