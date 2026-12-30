#pragma once

#include "sprite.h"

// Pixel-art pieces for the three new printer machines (THE LASER POINTER,
// THE MORTAR POD, THE BORG CUBE).  Hand-written ASCII grids in the same
// riveted plate-metal / copper-pipe style as the scaffold tiles and the
// printer's gantry: boxy chassis, hazard stripes, vents, sensors, ammo drums,
// fat grenade barrels, copper pressure tanks and a dark assimilation cube.  Machines only.
struct BossSpriteSet {
    SpriteTexture gantryTile;      // 16x16 source
    SpriteTexture trolley;         // 40x14 source
    SpriteTexture rod;             // 4x12 source
    SpriteTexture spreader;        // 36x8 source
    SpriteTexture bridge;          // 64x10 source
    SpriteTexture columnTile;      // 12x12 source
    SpriteTexture pointerHead;     // 60x44 source (laser-pointer print head)
    SpriteTexture mortarPod;       // 56x60 source (hanging grenade-launcher turret pod)
    SpriteTexture borgCube;        // 56x52 source (assimilation cube that drops solder cyborgs)
    SpriteTexture joint;           // 8x8 source

    int gantryTileWidth;
    int gantryTileHeight;
    int trolleyWidth;
    int trolleyHeight;
    int rodWidth;
    int rodHeight;
    int spreaderWidth;
    int spreaderHeight;
    int bridgeWidth;
    int bridgeHeight;
    int columnTileWidth;
    int columnTileHeight;
    int pointerHeadWidth;
    int pointerHeadHeight;
    int mortarPodWidth;
    int mortarPodHeight;
    int borgCubeWidth;
    int borgCubeHeight;
    int jointWidth;
    int jointHeight;
};

// Uploads the boss sprites on first use (requires a current GL context) and
// returns the shared set.
const BossSpriteSet& boss_sprites_get();
