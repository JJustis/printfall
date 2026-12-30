#pragma once

#include "sprite.h"

enum class EnemyType : int; // defined in enemy.h; enum class allows forward declaration

static const int ENEMY_SPRITE_SIZE = 24;

// GPU texture for an enemy type's full pixel art. The printer's row-by-row
// reveal is done at draw time via sprite_draw_partial_vertical, so only one
// texture per enemy type needs to exist.
SpriteTexture enemy_sprite_create(EnemyType type);

// Multi-section flying mekacentipede parts (same 24x24 grid): 0 = head,
// 1 = body segment, 2 = thruster tail.
SpriteTexture enemy_sprite_create_centipede_part(int part);

// Dropship-delivered people (24x24 grid), drawn in the protagonist's power-suit
// style: 4-frame run cycle (frames 0-3) plus a standing/waving frame (4).
// Hostile troopers wear steel plate, red visor and carry a rifle; friendly
// settlers wear the orange suit with a green visor.
struct HumanoidSprites {
    SpriteTexture frames[5];
};
HumanoidSprites enemy_sprites_create_humanoid(bool friendly);

// Solder cyborg: the hostile trooper body rebuilt in dark gunmetal with green
// visor, green solder-arm glow and dangling green-tipped solder glands.
HumanoidSprites enemy_sprites_create_cyborg();
