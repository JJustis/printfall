#pragma once

#include "sprite.h"

// A 16x32 pixel-art tile of open two-layer scaffolding with a copper pipe
// clamped through it, meant to be drawn at 2x scale (32x64px) with
// nearest-neighbor filtering for a chunky, blocky retro look.  Transparent
// pixels are intentionally empty so the open bracing shows the background.
SpriteTexture tile_create_platform_texture();

// 32x32 pixel-art crumbling scaffold frames (stage 0..2): cracks, missing
// chunks and glowing embers, used while a breakable platform's fuse burns.
SpriteTexture tile_create_degrade_texture(int stage);

// 16x24 pixel-art hazard tile: red-hot metal spikes on top of a glowing red
// rail and a steel plate with rivets, with a copper pipe band underneath.
SpriteTexture tile_create_spike_texture();

// Visual height of the scaffold below a platform's top surface (the collision
// height stays thin; the second layer and pipe hang beneath it as decor).
float tile_platform_visual_height(float tileScale);

void tile_draw_platform(const SpriteTexture& tileTexture, float x, float y, float width, float height, float tileScale);

// Draws the spiked hazard platform tiled horizontally at the given scale.
void tile_draw_spike_platform(const SpriteTexture& spikeTexture, float x, float y, float width, float tileScale);

// Draws a pop-in/pop-out ghost platform: only the top `reveal` fraction
// (0..1) of the scaffold is visible, sliding out downward from a slot at its
// top edge. Drawn see-through with the given tint and alpha so the background
// shows through the bracing.
void tile_draw_platform_pop(const SpriteTexture& tileTexture, float x, float y,
                             float width, float tileScale, float reveal, float alpha);

// Draws only the bottom `visibleFraction` (0..1) of the platform, used for the
// bottom-up reveal while the printer is building it.
void tile_draw_platform_partial(const SpriteTexture& tileTexture, float x, float y,
                                 float width, float height, float tileScale,
                                 float visibleFraction);
