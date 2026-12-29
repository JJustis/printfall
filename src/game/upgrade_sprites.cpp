#include "upgrade_sprites.h"

#include <cstring>
#include <vector>

static const Pixel COL_NONE      = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE   = { 14, 13, 22, 255 };
static const Pixel COL_INK       = { 80, 220, 240, 255 };
static const Pixel COL_INK_BRIGHT = { 205, 250, 255, 255 };
static const Pixel COL_ORANGE    = { 255, 180, 60, 255 };
static const Pixel COL_ORANGE_D  = { 215, 110, 40, 255 };
static const Pixel COL_YELLOW    = { 250, 225, 110, 255 };

// clang-format off
static const char* SPREAD_ROWS[16] = {
    "................",
    "..........####..",
    ".........#CCcc#.",
    "..........####..",
    "................",
    "...........####.",
    "..........#CCcc#",
    "...........####.",
    "................",
    "..........####..",
    ".........#CCcc#.",
    "..........####..",
    "................",
    "................",
    "................",
    "................",
};

static const char* PIERCING_ROWS[16] = {
    "................",
    "................",
    ".......##.......",
    "......#CC#......",
    ".....#CCCc#.....",
    "....#CCCCc#.....",
    "...#CCCCCc#.....",
    "..#CCCCCCc#.....",
    "...#CCCCCc#.....",
    "....#CCCCc#.....",
    ".....#CCCc#.....",
    "......#CC#......",
    ".......##.......",
    "................",
    "................",
    "................",
};

static const char* BOUNCING_ROWS[16] = {
    "................",
    "..####..........",
    ".#CCCC#.........",
    ".#CcCc#.........",
    "..####..........",
    "....#...........",
    "....#...........",
    ".....#..........",
    "......#.........",
    ".......#........",
    "........##......",
    ".......#CC#.....",
    "........##......",
    "................",
    "..###########...",
    "................",
};

static const char* EXPLOSIVE_ROWS[16] = {
    "................",
    "...........#....",
    "..........#y#...",
    "...........#....",
    ".....####.......",
    "....#OOOO#......",
    "...#OOyyOO#.....",
    "..#OOyOOyOO#....",
    "..#OoOOOOoO#....",
    "..#OoOOOOoO#....",
    "..#OOoOOoOO#....",
    "...#OOOOOO#.....",
    "....#OOOO#......",
    ".....####.......",
    "................",
    "................",
};
// clang-format on

static Pixel char_to_color(char c) {
    switch (c) {
        case '#': return COL_OUTLINE;
        case 'C': return COL_INK_BRIGHT;
        case 'c': return COL_INK;
        case 'O': return COL_ORANGE;
        case 'o': return COL_ORANGE_D;
        case 'y': return COL_YELLOW;
        default:  return COL_NONE;
    }
}

SpriteTexture upgrade_sprite_create(BulletUpgrade upgrade) {
    const char* const* rows = SPREAD_ROWS;
    switch (upgrade) {
        case BulletUpgrade::Spread:    rows = SPREAD_ROWS; break;
        case BulletUpgrade::Piercing:  rows = PIERCING_ROWS; break;
        case BulletUpgrade::Bouncing:  rows = BOUNCING_ROWS; break;
        case BulletUpgrade::Explosive: rows = EXPLOSIVE_ROWS; break;
        default: break;
    }

    static std::vector<Pixel> pixels(16 * 16);
    for (int row = 0; row < 16; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < 16; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * 16 + col] = char_to_color(c);
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = 16;
    frame.height = 16;
    return sprite_upload(frame);
}
