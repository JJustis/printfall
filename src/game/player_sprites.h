#pragma once

#include "sprite.h"

enum class PlayerAnim {
    Idle,
    Run,
    Jump,
    Fall,
};

struct PlayerSpriteSet {
    SpriteTexture idle[2];
    int idleFrameCount;

    SpriteTexture run[4];
    int runFrameCount;

    SpriteTexture jump[1];
    SpriteTexture fall[1];

    SpriteTexture tuck; // tucked airborne pose (rotated for the front flip)

    int spriteWidth;
    int spriteHeight;
};

PlayerSpriteSet player_sprites_load();

// Picks the current frame texture based on animation state and elapsed time.
const SpriteTexture& player_sprites_get_frame(const PlayerSpriteSet& set, PlayerAnim anim, float animTime);
