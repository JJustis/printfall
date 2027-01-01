#pragma once

#include "sprite.h"

// Pixel-art pieces for the printer machines (THE EMBOSSER, THE INK HYDRA,
// THE SHREDDER, THE LASER POINTER, THE MORTAR POD, THE BORG CUBE).  Hand-written ASCII grids in the same
// riveted plate-metal / copper-pipe style as the scaffold tiles and the
// printer's gantry: boxy chassis, hazard stripes, vents, sensors, ammo drums,
// fat grenade barrels, copper pressure tanks and a dark assimilation cube.  Machines only.
struct BossSpriteSet {
    SpriteTexture gantryTile;      // 16x16 source
    SpriteTexture embossPress;     // 88x42 source (THE EMBOSSER hammer block, drawn 2x = 176x84)
    SpriteTexture hydraManifold;   // 106x16 source (INK HYDRA ceiling manifold bar, drawn 2x)
    SpriteTexture hydraTank;       // 36x36 source (INK HYDRA heart tank, sealed, drawn 2x)
    SpriteTexture hydraTankOpen;   // 36x36 source (INK HYDRA heart tank, burst open, drawn 2x)
    SpriteTexture hydraPod;        // 30x30 source (INK HYDRA nozzle pod, centre at 15,13, drawn 2x)
    SpriteTexture shredRail;       // 16x9 source (SHREDDER overhead rail tile, drawn 2x)
    SpriteTexture shredTrolley;    // 48x10 source (SHREDDER rail trolley block, drawn 2x)
    SpriteTexture shredCarriage;   // 70x38 source (SHREDDER carriage housing, drawn 2x = 140x76)
    SpriteTexture shredCore;       // 34x28 source (SHREDDER motor core hatch, closed, drawn 2x)
    SpriteTexture shredCoreOpen;   // 34x28 source (SHREDDER motor core, burst open molten, drawn 2x)
    SpriteTexture shredBlade;      // 54x54 source (SHREDDER saw blade, rotated, drawn 2x)
    SpriteTexture shredShot;       // 10x10 source (SHREDDER flying saw projectile, rotated, drawn 2x)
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
    int embossPressWidth;
    int embossPressHeight;
    int hydraManifoldWidth;
    int hydraManifoldHeight;
    int hydraTankWidth;
    int hydraTankHeight;
    int hydraTankOpenWidth;
    int hydraTankOpenHeight;
    int hydraPodWidth;
    int hydraPodHeight;
    int shredRailWidth;
    int shredRailHeight;
    int shredTrolleyWidth;
    int shredTrolleyHeight;
    int shredCarriageWidth;
    int shredCarriageHeight;
    int shredCoreWidth;
    int shredCoreHeight;
    int shredCoreOpenWidth;
    int shredCoreOpenHeight;
    int shredBladeWidth;
    int shredBladeHeight;
    int shredShotWidth;
    int shredShotHeight;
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
