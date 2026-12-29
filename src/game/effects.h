#pragma once

#include <vector>

#include "sprite.h"

struct Explosion {
    float x, y;
    float maxRadius;
    float timer;      // seconds remaining
    float duration;   // total lifetime
};

struct ExplosionSystem {
    std::vector<Explosion> explosions;
};

struct BlastSprites {
    SpriteTexture explosion[5]; // 24x24 pixel-art explosion frames
    SpriteTexture hit[3];       // 16x16 pixel-art impact sparks
};

// Uploads the pixel-art explosion + hit-spark frames.
BlastSprites blast_sprites_load();

void explosion_system_spawn(ExplosionSystem& system, float x, float y, float radius);

void explosion_system_update(ExplosionSystem& system, float deltaTime);
