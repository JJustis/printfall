#pragma once

#include "sprite.h"

// Pixel-art checkpoint terminal: a wall-mounted computer cabinet with a CRT
// screen (blinking prompt when idle, bright green check when activated),
// keyboard shelf, pedestal and copper cables. Drawn at 2x (32x48px).
struct CheckpointSpriteSet {
    SpriteTexture idle[2];   // screen prompt blink frames
    SpriteTexture active[2]; // green "saved" check blink frames
    int width;
    int height;
};

CheckpointSpriteSet checkpoint_sprites_load();

const SpriteTexture& checkpoint_sprites_get_frame(const CheckpointSpriteSet& set, bool active, float time);
