#include "upgrade_sprites.h"

#include <cstring>
#include <vector>

static const Pixel COL_OUTLINE = { 16, 14, 24, 255 };
static const Pixel COL_SUIT = { 226, 84, 42, 255 };
static const Pixel COL_SUIT_D = { 160, 48, 34, 255 };
static const Pixel COL_SUIT_L = { 255, 150, 60, 255 };
static const Pixel COL_SUIT_HI = { 255, 186, 120, 255 };
static const Pixel COL_GOLD = { 250, 210, 90, 255 };
static const Pixel COL_GOLD_D = { 190, 140, 50, 255 };
static const Pixel COL_VISOR = { 140, 245, 160, 255 };
static const Pixel COL_VISOR_D = { 30, 90, 70, 255 };
static const Pixel COL_CYAN = { 90, 220, 240, 255 };
static const Pixel COL_CYAN_D = { 40, 140, 180, 255 };
static const Pixel COL_WHITE = { 255, 245, 255, 255 };
static const Pixel COL_METAL_L = { 176, 188, 212, 255 };
static const Pixel COL_METAL = { 110, 120, 144, 255 };
static const Pixel COL_METAL_D = { 62, 70, 92, 255 };
static const Pixel COL_BORE = { 14, 16, 24, 255 };
static const Pixel COL_RED = { 220, 60, 50, 255 };
static const Pixel COL_RED_D = { 140, 34, 40, 255 };
static const Pixel COL_MAGENTA = { 240, 80, 210, 255 };
static const Pixel COL_MAGENTA_D = { 140, 40, 120, 255 };
static const Pixel COL_NONE = { 0, 0, 0, 0 };

// clang-format off
static const char* SPREAD_ROWS[24] = {
    "........................",
    "........................",
    "....................oo..",
    "...................oWWo.",
    "...................oWGo.",
    ".................ooCCo..",
    "...............ooCCoo...",
    "..............oCCoo.....",
    "............ooCCWo......",
    "..ooooo...ooCCWWo.......",
    ".oOhOOOoooCCWWoo.....oo.",
    ".oOOOYOoCCWWoooooooooWWo",
    ".oOOOYWCCCCWWWWWWWWCCWGo",
    ".oDOOOOoCCWWooooooooooo.",
    "..ooooo.ooCCWWoo........",
    "..........ooCCWWo.......",
    "............ooCCWo......",
    "..............oCCoo.....",
    "...............ooCCooo..",
    ".................ooCWWo.",
    "...................oWGo.",
    "....................oo..",
    "........................",
    "........................",
};

static const char* PIERCING_ROWS[24] = {
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    ".....ooo................",
    "....ohYYo...............",
    "....oYYYooooooooooo.....",
    "..oooYyYMmmmmWCCCCCoo...",
    ".oMmmYYYmMmmmCGGGGGGCoo.",
    ".omdmYYYmmmmmWWWWWWWWWWo",
    "..oooYyYmmdmmCGGGGGGCoo.",
    "....oYYYoooooWCCCCCoo...",
    "....oYYyo....oooooo.....",
    ".....ooo................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
};

static const char* BOUNCING_ROWS[24] = {
    "........................",
    "........................",
    "........................",
    "........o...........o...",
    ".....oooGooo.......oCo..",
    "....oGGgGGGGo.....o.o...",
    "...oGgWGggGGGo...oCo....",
    "...oGWWWGgGGGo..o.o.....",
    "...ogGWGGGgGGo.oCo....o.",
    "..oGGgGGGgGGGGooWGo..oMo",
    "...oGggGggGGGo.oGGo.oMmm",
    "...oGGGgGGGGGo..oo.oMmmo",
    "...oGGGGGGGgGo....omMmdo",
    "....oGGGGGgGo.....oMmdo.",
    ".....oooGooCo....oMmdo..",
    "........o..oCo..oMmmdo..",
    "............oCooMmmdo...",
    "............oComMmdo....",
    "............oooMmdo.....",
    "...........oCoMmmdo.....",
    "...........oommmdo......",
    "..........oCoomdo.......",
    "...........o..oo........",
    "........................",
};

static const char* EXPLOSIVE_ROWS[24] = {
    "..................oLo...",
    ".................oYYYo..",
    "................oLYWYYo.",
    "...............oomYYYo..",
    "..............ommooLo...",
    "............oomoo..o....",
    ".........ooommo.........",
    "........oWMmMo..........",
    "........oMMMdoo.........",
    ".......ohOOOOOOo........",
    "......ohhhOOOOOOo.......",
    ".....ohWhhhODOOOOo......",
    ".....oOhhhOOODDOOo......",
    ".....oYYYYYhYYYYYo......",
    "....oOYYYYYYYYYYYOo.....",
    ".....oyYYYYYYYYYyo......",
    ".....oOOODDDDDDDOo......",
    ".....oOOODDDDDDDOo......",
    "......oOOODDDDDOo.......",
    ".......oOOOODOOo........",
    "........oooOooo.........",
    "...........o............",
    "........................",
    "........................",
};

static const char* MULTI_ROWS[24] = {
    "........................",
    "........................",
    ".............oo.........",
    "............oRRooo......",
    "............oRRMMmoo....",
    ".............odddMWYo...",
    "..............ooodYYo...",
    ".................ooo....",
    "..oooooooo..............",
    ".ohhhhhmmMo.............",
    ".ohhhhhmmMo.............",
    ".oOMOOOmmmo....ooooooo..",
    ".oOhYYYmmmo...oRRMMMWYo.",
    ".oOYYYymmmo...oRRdddYYo.",
    ".oOOOOOmmmo....ooooooo..",
    ".oDDDDDmmdo.............",
    ".oDDDDDmmdo.............",
    "..oooooooo..............",
    ".................ooo....",
    "..............oooMWYo...",
    ".............oMMMdYYo...",
    "............oRRdddoo....",
    "............oRRooo......",
    ".............oo.........",
};

static const char* LASER_ROWS[24] = {
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "..............o.........",
    ".............oCo........",
    "..ooooooo...oGo.........",
    ".ohhhhhhho.oGo..........",
    ".ohhhhWMMMooooooooooooo.",
    ".oOOOOMMMMMmccccccccccco",
    ".oOOOOMYYMmmWWWCWCWCWCWo",
    ".oOOOOMYyMmmWWCWCCWCCWCo",
    ".oOOOOMMMMmdccccccccccco",
    ".oDDDDddddooooooooooooo.",
    ".oDDDDDDDo.oGo..........",
    "..ooooooo...oGo.........",
    ".............oCo........",
    "..............o.........",
    "........................",
    "........................",
    "........................",
    "........................",
};

static const char* ARC_ROWS[24] = {
    "........................",
    "........................",
    ".....o............o.....",
    "....oMo..........oMo....",
    "...oWMMo........oWMMo...",
    "..oMMMMWo....o.oMWMMMo..",
    "...oMMMoWo..oWooWMMMo...",
    "....oMMooWooYooWWWMo....",
    "....oMMooYWoYoWYoMMo....",
    "....oMMoYoWYooYooMMo....",
    "....oMmWo.oYooWooMmo....",
    "....oMmo...oWWo.oMmo....",
    "....oMmo...oWWo.oMmo....",
    "....oMmo....oYo.oMmo....",
    "....oMmo.....oYooMmo....",
    "....oYmo.....oYooMYo....",
    "....oMmo......oWoMmo....",
    "....oMmo.......ooMmo....",
    "...ooMmoo......ooMmoo...",
    "..oMMMmMMo....oMMMmMMo..",
    "..ommmmmmo....ommmmmmo..",
    "..odhOOOmo....omhOOOdo..",
    "...oOOOOo......oOOOOo...",
    "....oooo........oooo....",
};

// clang-format on

static Pixel char_to_color(char c) {
    switch (c) {
        case 'o': return COL_OUTLINE;
        case 'O': return COL_SUIT;
        case 'D': return COL_SUIT_D;
        case 'L': return COL_SUIT_L;
        case 'h': return COL_SUIT_HI;
        case 'Y': return COL_GOLD;
        case 'y': return COL_GOLD_D;
        case 'G': return COL_VISOR;
        case 'g': return COL_VISOR_D;
        case 'C': return COL_CYAN;
        case 'c': return COL_CYAN_D;
        case 'W': return COL_WHITE;
        case 'M': return COL_METAL_L;
        case 'm': return COL_METAL;
        case 'd': return COL_METAL_D;
        case 'k': return COL_BORE;
        case 'R': return COL_RED;
        case 'r': return COL_RED_D;
        case 'P': return COL_MAGENTA;
        case 'p': return COL_MAGENTA_D;
        default:  return COL_NONE;
    }
}

SpriteTexture upgrade_sprite_create(BulletUpgrade upgrade) {
    const char* const* rows = SPREAD_ROWS;
    switch (upgrade) {
        case BulletUpgrade::Spread: rows = SPREAD_ROWS; break;
        case BulletUpgrade::Piercing: rows = PIERCING_ROWS; break;
        case BulletUpgrade::Bouncing: rows = BOUNCING_ROWS; break;
        case BulletUpgrade::Explosive: rows = EXPLOSIVE_ROWS; break;
        case BulletUpgrade::MultiGrenade: rows = MULTI_ROWS; break;
        case BulletUpgrade::Laser: rows = LASER_ROWS; break;
        case BulletUpgrade::Arc: rows = ARC_ROWS; break;
        default: break;
    }

    static std::vector<Pixel> pixels(24 * 24);
    for (int row = 0; row < 24; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < 24; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * 24 + col] = char_to_color(c);
        }
    }
    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = 24;
    frame.height = 24;
    return sprite_upload(frame);
}
