#pragma once

#include "sprite.h"

// Pixel-art crew transport (36x24 grid, drawn at 2x = 72x48): a human-built
// military dropship with a tail fin, twin-pane cockpit, armored hull, hazard
// stripe, swept wing, rear engine and landing skids. Two liveries: friendly
// rescue transport (cyan stripes) and hostile gunship (red/orange stripes).
SpriteTexture dropship_sprite_create(bool hostile);
