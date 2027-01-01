#pragma once

#include "sprite.h"

// Pixel-art futuristic crew transport (36x24 grid, drawn at 2x = 72x48): a
// sleek void-skiff hover craft, not a shuttle. Swept tail fin and ventral
// stabiliser, smooth violet alloy hull with a white sheen, glowing bubble
// canopy, ion thruster nozzle at the rear, antenna beacon, a bright energy
// seam along the flank and an antigrav hover strip under the belly.
// Two liveries: friendly rescue skiff (cyan energy) and hostile raider
// (red/gold energy strips, same hull).
SpriteTexture dropship_sprite_create(bool hostile);
