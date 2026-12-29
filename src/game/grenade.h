#pragma once

static const int MAX_GRENADES = 8;

struct Platform;
struct EnemySystem;

struct Grenade {
    float x, y;
    float velocityX, velocityY;
    float fuseTimer; // seconds until it explodes
    bool active;
    bool exploded;    // true for exactly one frame, the frame it explodes
    float explosionRadius;
    bool sticky;      // if true, stops dead and attaches on first contact instead of bouncing
    bool stuck;        // true once a sticky bomb has attached to something
};

struct GrenadeSystem {
    Grenade grenades[MAX_GRENADES];
};

GrenadeSystem grenade_system_create();

void grenade_system_throw(GrenadeSystem& system, float x, float y, float velocityX, float velocityY, bool sticky = false);

void grenade_system_update(GrenadeSystem& system, const Platform* platforms, int platformCount,
                            EnemySystem& enemies, float deltaTime);
