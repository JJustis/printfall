#include "dropship_sprites.h"

#include <cstring>
#include <vector>

static const Pixel COL_NONE     = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE  = { 16, 14, 24, 255 };
static const Pixel COL_BLACK    = { 10, 10, 18, 255 };
static const Pixel COL_DARK_MET = { 54, 60, 78, 255 };
static const Pixel COL_MID_MET  = { 88, 96, 120, 255 };
static const Pixel COL_LIGHT_MET= { 132, 142, 170, 255 };
static const Pixel COL_HIGHLIGHT= { 186, 198, 224, 255 };
static const Pixel COL_SHEEN    = { 238, 244, 255, 255 };
static const Pixel COL_COPPER_D = { 104, 66, 42, 255 };
static const Pixel COL_COPPER   = { 150, 100, 62, 255 };
static const Pixel COL_COPPER_L = { 196, 142, 86, 255 };
static const Pixel COL_COPPER_H = { 242, 198, 132, 255 };
static const Pixel COL_ORANGE   = { 255, 150, 60, 255 };
static const Pixel COL_GOLD     = { 250, 210, 90, 255 };
static const Pixel COL_RED      = { 226, 84, 42, 255 };
static const Pixel COL_RED_D    = { 160, 48, 34, 255 };
static const Pixel COL_INK      = { 80, 220, 240, 255 };
static const Pixel COL_INK_BR   = { 190, 250, 255, 255 };
static const Pixel COL_INK_DEEP = { 24, 60, 80, 255 };
static const Pixel COL_GREEN    = { 60, 160, 90, 255 };
static const Pixel COL_GREEN_L  = { 120, 220, 150, 255 };

static const int SHIP_SPRITE_W = 36;
static const int SHIP_SPRITE_H = 24;

static Pixel ship_color(char c) {
    switch (c) {
        case 'o': return COL_OUTLINE;
        case 'k': return COL_BLACK;
        case 'd': return COL_DARK_MET;
        case 'm': return COL_MID_MET;
        case 'l': return COL_LIGHT_MET;
        case 'h': return COL_HIGHLIGHT;
        case 'w': return COL_SHEEN;
        case 'P': return COL_COPPER;
        case 'L': return COL_COPPER_L;
        case 'H': return COL_COPPER_H;
        case 'D': return COL_COPPER_D;
        case 'O': return COL_ORANGE;
        case 'Y': return COL_GOLD;
        case 'R': return COL_RED;
        case 'r': return COL_RED_D;
        case 'c': return COL_INK;
        case 'C': return COL_INK_BR;
        case 'b': return COL_INK_DEEP;
        case 'g': return COL_GREEN;
        case 'G': return COL_GREEN_L;
        default:  return COL_NONE;
    }
}

// clang-format off
static const char* SHIP_FRIEND_ROWS[SHIP_SPRITE_H] = {
"..........w.........................",
    "..........o.........................",
    ".....ooco.o.........................",
    "......dcm.o.........................",
    "......dmh.o.........................",
    ".....ddml.o.w............g..........",
    ".....ddmdooooooooooooooooooooo......",
    "...ommomomohhhhhhhhhhhhhhhhhoooooo..",
    "...ollo.lohwwwwwwwwwwwwwwwwolohhhoo.",
    "..ooooooohhhhmhhhhmhhhhhhmhohooCoCoo",
    ".oohhHmmolCcccccccccccccccllooococoo",
    "mkPcmPPmollllmlwwlwwoowoomlYoobooboo",
    "hkDcwlllohhhhmhwwhmwomcmomhkollhlmoo",
    "mkPdkdkdommmmdmlmmdmooooodmlccYOmho.",
    ".oomkmkmoddddmddddddmdddddmdddddo...",
    "..ooooooooommmmmmmmmoommmmmmo.......",
    "........ooommmmhhhhhhmmmo...........",
    ".......oommdoococccccoo..o..........",
    "......oollllmlom......m..m..........",
    ".....oCccdddoddo......o..o..........",
    "....owccbloodhmdo....odhmdo.........",
    "...ooRccco..........................",
    "....................................",
    "....................................",
};

static const char* SHIP_FOE_ROWS[SHIP_SPRITE_H] = {
    "..........w.........................",
    "..........o.........................",
    ".....ooRo.o.........................",
    "......dRm.o.........................",
    "......dmh.o.........................",
    ".....ddml.o.w............g..........",
    ".....ddmdooooooooooooooooooooo......",
    "...ommomomohhhhhhhhhhhhhhhhhoooooo..",
    "...ollo.lohwwwwwwwwwwwwwwwwolohhhoo.",
    "..ooooooohhhhmhhhhmhhhhhhmhohooCoCoo",
    ".oohhHmmolYRRRRRRRRRRRRRRRllooococoo",
    "mkPRmPPmollllmlwwlwwoowoomlYoobooboo",
    "hkDRwlllohhhhmhwwhmwomRmomhkollhlmoo",
    "mkPdkdkdommmmdmlmmdmooooodmlRRYOmho.",
    ".oomkmkmoddddmddddddmdddddmdddddo...",
    "..ooooooooommmmmmmmmoommmmmmo.......",
    "........ooommmmhhhhhhmmmo...........",
    ".......oommdooRoRRRRRoo..o..........",
    "......oollllmlom......m..m..........",
    ".....oYRRdddoddo......o..o..........",
    "....owRRrloodhmdo....odhmdo.........",
    "...ooRRRRo..........................",
    "....................................",
    "....................................",
};
// clang-format on

SpriteTexture dropship_sprite_create(bool hostile) {
    const char* const* rows = hostile ? SHIP_FOE_ROWS : SHIP_FRIEND_ROWS;

    static std::vector<Pixel> pixels(SHIP_SPRITE_W * SHIP_SPRITE_H);
    for (int row = 0; row < SHIP_SPRITE_H; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < SHIP_SPRITE_W; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * SHIP_SPRITE_W + col] = ship_color(c);
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = SHIP_SPRITE_W;
    frame.height = SHIP_SPRITE_H;
    return sprite_upload(frame);
}
