#pragma once

#include "sprite.h"

// Pixel-art projectiles: the four bullet upgrades, the hostile orb bullet and
// the mortar-pod grenade shell.  Hand-written ASCII grids in the same palette
// as the boss machines, uploaded once with nearest-neighbour filtering.
struct BulletSprites {
    SpriteTexture basic;      // 5x5 source (plain yellow round)
    SpriteTexture spread;     // 7x5 source (cyan dart, points right -> rotate to velocity)
    SpriteTexture piercing;   // 11x7 source (teal lance, points right -> rotate to velocity)
    SpriteTexture bouncing;   // 6x6 source (green ricochet round)
    SpriteTexture explosive;  // 8x8 source (red-orange bomb round)
    SpriteTexture enemyOrb;   // 7x7 source (hostile magenta orb)
    SpriteTexture grenade;    // 12x12 source (steel mortar shell with red band)
};

const BulletSprites& bullet_sprites_get();
