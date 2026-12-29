#pragma once

#include "sprite.h"

// Pixel-art pieces for the 3D-printer boss that fills the top of the screen.
enum class BossCoreFrame {
    Closed = 0,
    Exposed = 1,
    Hit = 2,
};

struct PrinterSpriteSet {
    SpriteTexture gantryTile;   // 16x32 source, tiles horizontally
    SpriteTexture head;         // 32x48 source print head carriage
    SpriteTexture core[3];      // 20x20 source boss core frames

    int gantryTileWidth;
    int gantryTileHeight;
    int headWidth;
    int headHeight;
    int coreSize;
};

PrinterSpriteSet printer_sprites_load();
