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

// Small square pixel-art particles (sparks, embers, smoke puffs, debris).
// Drawn as flat 2-4 px blocks that shrink and fade, matching the sprites.
struct PixelParticle {
    float x, y;
    float velocityX, velocityY;
    float life;
    float maxLife;
    float size;
    float gravity;
    float r, g, b;
};

static const int MAX_PIXEL_PARTICLES = 400;

struct ParticleSystem {
    PixelParticle particles[MAX_PIXEL_PARTICLES];
    int cursor;
};

struct BlastSprites {
    SpriteTexture explosion[5]; // 24x24 pixel-art explosion frames
    SpriteTexture hit[3];       // 16x16 pixel-art impact sparks
};

// Uploads the pixel-art explosion + hit-spark frames.
BlastSprites blast_sprites_load();

void explosion_system_spawn(ExplosionSystem& system, float x, float y, float radius);

void explosion_system_update(ExplosionSystem& system, float deltaTime);

ParticleSystem particle_system_create();

void particle_spawn(ParticleSystem& system, float x, float y, float velocityX, float velocityY,
                    float life, float size, float r, float g, float b, float gravity = 0.0f);

// Fires `count` particles in a fan centred on baseAngle (radians) spanning `cone`
// radians; speeds and lifetimes are jittered deterministically.
void particle_burst(ParticleSystem& system, float x, float y, int count, float baseAngle,
                    float cone, float speedMin, float speedMax, float life, float size,
                    float r, float g, float b, float gravity = 0.0f);

void particle_system_update(ParticleSystem& system, float deltaTime);
