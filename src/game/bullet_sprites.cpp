#include "bullet_sprites.h"

#include <vector>

static const Pixel BULCOL_NONE      = { 0, 0, 0, 0 };
static const Pixel BULCOL_OUTLINE   = { 14, 13, 22, 255 };
static const Pixel BULCOL_DARK_MET  = { 52, 58, 76, 255 };
static const Pixel BULCOL_MID_MET   = { 86, 94, 118, 255 };
static const Pixel BULCOL_LIGHT_MET = { 130, 140, 168, 255 };
static const Pixel BULCOL_HIGHLIGHT = { 184, 196, 222, 255 };
static const Pixel BULCOL_SHEEN     = { 238, 244, 255, 255 };
static const Pixel BULCOL_GROOVE    = { 28, 30, 42, 255 };
static const Pixel BULCOL_BLACK     = { 16, 16, 24, 255 };
static const Pixel BULCOL_DEEP      = { 8, 8, 14, 255 };
static const Pixel BULCOL_COPPER_D  = { 104, 66, 42, 255 };
static const Pixel BULCOL_COPPER_P  = { 150, 100, 62, 255 };
static const Pixel BULCOL_COPPER_L  = { 196, 142, 86, 255 };
static const Pixel BULCOL_COPPER_H  = { 242, 198, 132, 255 };
static const Pixel BULCOL_HAZ_Y     = { 250, 210, 90, 255 };
static const Pixel BULCOL_HAZ_Y2    = { 255, 236, 150, 255 };
static const Pixel BULCOL_RED_DARK  = { 150, 44, 40, 255 };
static const Pixel BULCOL_RED       = { 215, 70, 50, 255 };
static const Pixel BULCOL_ORANGE    = { 255, 150, 50, 255 };
static const Pixel BULCOL_INK_DEEP  = { 34, 120, 160, 255 };
static const Pixel BULCOL_INK       = { 80, 220, 240, 255 };
static const Pixel BULCOL_INK_HI    = { 205, 250, 255, 255 };
static const Pixel BULCOL_GRN_DEEP  = { 52, 110, 60, 255 };
static const Pixel BULCOL_GRN       = { 140, 220, 110, 255 };
static const Pixel BULCOL_GRN_HI    = { 225, 255, 190, 255 };
static const Pixel BULCOL_PNK_DEEP  = { 86, 32, 86, 255 };
static const Pixel BULCOL_PNK       = { 196, 78, 196, 255 };
static const Pixel BULCOL_PNK_HI    = { 255, 150, 245, 255 };
static const Pixel BULCOL_AMBER     = { 255, 128, 44, 255 };

static Pixel bullet_char_to_color(char c) {
    switch (c) {
        case '#': return BULCOL_OUTLINE;
        case 'd': return BULCOL_DARK_MET;
        case 'm': return BULCOL_MID_MET;
        case 'l': return BULCOL_LIGHT_MET;
        case 'h': return BULCOL_HIGHLIGHT;
        case 'w': return BULCOL_SHEEN;
        case 'o': return BULCOL_GROOVE;
        case 'k': return BULCOL_BLACK;
        case 'g': return BULCOL_DEEP;
        case 'P': return BULCOL_COPPER_P;
        case 'L': return BULCOL_COPPER_L;
        case 'H': return BULCOL_COPPER_H;
        case 'D': return BULCOL_COPPER_D;
        case 'y': return BULCOL_HAZ_Y;
        case 'Y': return BULCOL_HAZ_Y2;
        case 'r': return BULCOL_RED_DARK;
        case 'R': return BULCOL_RED;
        case 'O': return BULCOL_ORANGE;
        case 'c': return BULCOL_INK;
        case 'C': return BULCOL_INK_HI;
        case 'b': return BULCOL_INK_DEEP;
        case 'e': return BULCOL_GRN_DEEP;
        case 'E': return BULCOL_GRN;
        case 'F': return BULCOL_GRN_HI;
        case 'p': return BULCOL_PNK_DEEP;
        case 'q': return BULCOL_PNK;
        case 'Q': return BULCOL_PNK_HI;
        case 'x': return BULCOL_AMBER;
        default:  return BULCOL_NONE;
    }
}


struct BulletSpriteRows {
    const char* const* rows;
    int width;
    int height;
};

static const char* BASIC_ROWS[5] = {
    ".oYo.",
    "oYwYo",
    "YwwwY",
    "oYwYo",
    ".oYo.",
};

static const char* SPREAD_ROWS[5] = {
    "..c....",
    ".bcCb..",
    "bccCccw",
    ".bcCb..",
    "..c....",
};

static const char* PIERCING_ROWS[7] = {
    "...bcccb...",
    "..bccCccb..",
    ".bccCCcccb.",
    "bccCwwwCcCw",
    ".bccCCcccb.",
    "..bccCccb..",
    "...bcccb...",
};

static const char* BOUNCING_ROWS[6] = {
    "..ee..",
    ".eFFe.",
    "eFwEEe",
    "eFEEEe",
    ".eEEe.",
    "..ee..",
};

static const char* EXPLOSIVE_ROWS[8] = {
    "...O....",
    "..OY....",
    ".rRRr...",
    "rROOYr..",
    "rOYwwOr.",
    "rROOYOr.",
    ".rROOr..",
    "..rrr...",
};

static const char* ENEMY_ORB_ROWS[7] = {
    "..ppp..",
    ".pqqqp.",
    "pqQQQqp",
    "pqQwQqp",
    "pqQQQqp",
    ".pqqqp.",
    "..ppp..",
};

static const char* GRENADE_ROWS[12] = {
    ".....w......",
    "....#Y#.....",
    "...#####....",
    "..#mmllm#...",
    ".#mllhhmmd#.",
    ".#mRROORdd#.",
    "#mmRROORmdd#",
    "#mmllmmmmdd#",
    "#mmmlmmmddd#",
    ".#mmmmdddd#.",
    "..#dddddd#..",
    "...######...",
};

static SpriteTexture upload_bullet_rows(const char* const* rows, int width, int height) {
    std::vector<Pixel> pixels((size_t)width * (size_t)height, BULCOL_NONE);
    for (int row = 0; row < height; row++) {
        const char* line = rows[row];
        for (int col = 0; col < width && line[col] != '\0'; col++) {
            pixels[(size_t)row * (size_t)width + (size_t)col] = bullet_char_to_color(line[col]);
        }
    }
    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = width;
    frame.height = height;
    return sprite_upload(frame);
}

const BulletSprites& bullet_sprites_get() {
    static BulletSprites sprites = [] {
        BulletSprites s = {};
        s.basic = upload_bullet_rows(BASIC_ROWS, 5, 5);
        s.spread = upload_bullet_rows(SPREAD_ROWS, 7, 5);
        s.piercing = upload_bullet_rows(PIERCING_ROWS, 11, 7);
        s.bouncing = upload_bullet_rows(BOUNCING_ROWS, 6, 6);
        s.explosive = upload_bullet_rows(EXPLOSIVE_ROWS, 8, 8);
        s.enemyOrb = upload_bullet_rows(ENEMY_ORB_ROWS, 7, 7);
        s.grenade = upload_bullet_rows(GRENADE_ROWS, 12, 12);
        return s;
    }();
    return sprites;
}
