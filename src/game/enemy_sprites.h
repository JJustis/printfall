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
