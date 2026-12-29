#include "printer_sprite.h"

#include <cstring>
#include <vector>

static const Pixel COL_NONE      = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE   = { 14, 13, 22, 255 };
static const Pixel COL_DARK_MET  = { 46, 50, 66, 255 };
static const Pixel COL_MID_MET   = { 74, 80, 102, 255 };
static const Pixel COL_LIGHT_MET = { 118, 128, 156, 255 };
static const Pixel COL_HIGHLIGHT = { 178, 190, 216, 255 };
static const Pixel COL_SHEEN     = { 236, 242, 255, 255 };
static const Pixel COL_GROOVE    = { 22, 24, 34, 255 };
static const Pixel COL_INK_DEEP  = { 34, 120, 160, 255 };
static const Pixel COL_INK       = { 80, 220, 240, 255 };
static const Pixel COL_INK_BRIGHT= { 205, 250, 255, 255 };
static const Pixel COL_RED_DARK  = { 150, 44, 40, 255 };
static const Pixel COL_RED       = { 215, 70, 50, 255 };
static const Pixel COL_ORANGE    = { 255, 180, 60, 255 };
static const Pixel COL_YELLOW    = { 250, 225, 110, 255 };
static const Pixel COL_WHITE     = { 250, 250, 255, 255 };
static const Pixel COL_BLACK     = { 18, 18, 26, 255 };

static Pixel char_to_color(char c) {
    switch (c) {
        case '#': return COL_OUTLINE;
        case 'd': return COL_DARK_MET;
        case 'm': return COL_MID_MET;
        case 'l': return COL_LIGHT_MET;
        case 'h': return COL_HIGHLIGHT;
        case 'w': return COL_SHEEN;
        case 'o': return COL_GROOVE;
        case 'b': return COL_INK_DEEP;
        case 'c': return COL_INK;
        case 'C': return COL_INK_BRIGHT;
        case 'r': return COL_RED_DARK;
        case 'R': return COL_RED;
        case 'O': return COL_ORANGE;
        case 'y': return COL_YELLOW;
        case 'k': return COL_BLACK;
        case '.': return COL_NONE;
        default:  return COL_NONE;
    }
}

// Riveted plate-metal gantry guide (tiles horizontally) and print-head
// carriage with its boss core.  Sheen highlights use 'h'/'w'.
// clang-format off
static const char* GANTRY_ROWS[32] = {
    "hhhhhhhhhhhhhhhh",
    "llllllllllllllll",
    "llllllllllllllll",
    "dmmmmmmmmmmmmmmd",
    "dmwhmwhmmmmwhmmd",
    "dmhdmmhwmmmhdmmd",
    "dmmmmmmhhmmmllmd",
    "dmmmlllllllmmlmd",
    "dmwhmmmmmmmwhmmd",
    "dmhdmmmmmmmhdmmd",
    "dmmmmmmmmmmmmmmd",
    "dddddddddddddddd",
    "################",
    "oooooooooooooooo",
    "oooooooooooooooo",
    "oooooooooooooooo",
    "oooooooooooooooo",
    "################",
    "dddddddddddddddd",
    "dmmmmmmmmmmmmmmd",
    "dmwhmmmmmwhwhmmd",
    "dmhdmmmmmmhwdmmd",
    "dmmmmmmmmmmhhmmd",
    "dmmmmmmccmmmllmd",
    "dmmmmmmCCmmmmmmd",
    "dmmmmmmccmmmmmmd",
    "dmwhmmmmmmmwhmmd",
    "dmhdmmmmmmmhdmmd",
    "dmmmmmmmmmmmmmmd",
    "dmmmmmmmmmmmmmmd",
    "llllllllllllllll",
    "#hhhhhhhhhhhhhh#",
};

static const char* HEAD_ROWS[48] = {
    "..............############..............",
    "..............#hwhlldllll#..............",
    "..............#whllldlwhl#..............",
    "..............#hdmmmmmhdm#..............",
    "..............############..............",
    ".....##############################.....",
    "..####################################..",
    "...#hhwwhhhhhhdhhhhhhhhhhdhhhhhhhhhl#...",
    "...#lllllhwllldlllllllllldllllmmmmmm#...",
    "...#mwhmmmmhwhdmwhccccwhmdmmwhmmmwhm#...",
    "...#mhooommmhddmhdcCCchdmdmmhdooohdm#...",
    "...#ddddddddddddddccccdddddddddddddd#...",
    "...#llllllllllllllllllllllllllllllll#...",
    "...#ll########################dddddd#...",
    "...#whlmd#kkkkkkkkkkkkkkkkkkkk#dmllh#...",
    "...#whlmd#kkkkkkkkkkkkkkkkkkkk#dmllh#...",
    "...#wwhmd#kkkkkkkkkkkkkkkkkkkk#dmwhh#...",
    "...#whdmd#kkkkkkkkkkkkkkkkkkkk#dmhdh#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hwmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hwmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hhmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hhmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hwhmb#kkkkkkkkkkkkkkkkkkkk#bmwhl#...",
    "...#hhdmb#kkkkkkkkkkkkkkkkkkkk#bmhdl#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#hlmmb#kkkkkkkkkkkkkkkkkkkk#bmmll#...",
    "...#llmdd#kkkkkkkkkkkkkkkkkkkk#ddmlh#...",
    "...#llmdd#kkkkkkkkkkkkkkkkkkkk#ddmlh#...",
    "...#lwhdd#kkkkkkkkkkkkkkkkkkkk#ddwhh#...",
    "...#lhddd#kkkkkkkkkkkkkkkkkkkk#ddhdh#...",
    "...#..########################......#...",
    "...#lwhwwlllwhlllllllllllllllllllwhl#...",
    "...#mhdmmhhmhdmmmmmmmmmmmmmmmmllmhdm#...",
    "...#ykkyykkyykkyykkyykkyykkyykkyykky#...",
    "...#dddddddddddddddddddddddddddddddd#...",
    "....################################....",
    "........########################........",
    "........#whwhlllllllllmmmmmmwhm#........",
    "........########################........",
    "............################............",
    "............#lmoooooooooomd#............",
    "..............#moooooooom#..............",
    "...............#oOOOOOOo#...............",
    "................#OOYYOO#................",
};

static const char* CORE_CLOSED_ROWS[20] = {
    "hhhhhh########hlllll",
    "hwhh#####h######lwhd",
    "hhd###hhhhhhl####hdd",
    "hh##hhhllllllll###dd",
    "h##hlhllllllmmlm###d",
    "h##hhll######mmmm##d",
    "##hhll#mm##mm#mdm###",
    "##hll#kkk##kkk#ddm##",
    "##hll#mmmRRmmm#ddm##",
    "#hhllkkkRRRRkkkddd##",
    "##hllmmmRRRRmmmddd##",
    "##hll#kkkRRkkk#ddd##",
    "##llm#mmm##mmm#ddd##",
    "###lmm#kk##kk#ddd###",
    "h##llmm######dddd##m",
    "l###mmdddddddddm###m",
    "ll###mmdddddddd###mm",
    "lwh####mmdddd####whm",
    "lhdd############mhdm",
    "lddddd########mmmmmm",
};

static const char* CORE_EXPOSED_ROWS[20] = {
    "hhhhhh########hlllll",
    "hwhh#####h######lwhd",
    "hhd###hhhhhhl####hdd",
    "hh##hhhCCCCCCll###dd",
    "h##hlhCCR##RCClm###d",
    "h##hhCRRo##oRRcmm##d",
    "##hhCRooO##OooRcm###",
    "##hCCRoOy##yOoRccm##",
    "##hCRoOyywwyyOoRcm##",
    "#hhC####wwww####cd##",
    "##hC####wwww####cd##",
    "##hCRoOyywwyyooRcd##",
    "##lCCRoOy##yooRccd##",
    "###lCRooO##oooRcd###",
    "h##llcRRo##oRRcdd##m",
    "l###mmccR##Rccdm###m",
    "ll###mmccccccdd###mm",
    "lwh####mmdddd####whm",
    "lhdd############mhdm",
    "lddddd########mmmmmm",
};

static const char* CORE_HIT_ROWS[20] = {
    "hhhhhh########hlllll",
    "hwhh#####h######lwhd",
    "hhd###hhhhhhl####hdd",
    "hh##hhhwwwwwwll###dd",
    "h##hlhwwyCCywwlm###d",
    "h##hhwyyyCCyyywmm##d",
    "##hhwyyywCCwyyywm###",
    "##hwwyywwCCwwyywwm##",
    "##hwyywwwwwwwwyywm##",
    "#hhwCCCCwwwwCCCCwd##",
    "##hwCCCCwwwwCCCCwd##",
    "##hwyywwwwwwwwyywd##",
    "##lwwyywwCCwwyywwd##",
    "###lwyyywCCwyyywd###",
    "h##llwyyyCCyyywdd##m",
    "l###mmwwyCCywwdm###m",
    "ll###mmwwwwwwdd###mm",
    "lwh####mmdddd####whm",
    "lhdd############mhdm",
    "lddddd########mmmmmm",
};
// clang-format on

static const int GANTRY_W = 16;
static const int GANTRY_H = 32;
static const int HEAD_W = 40;
static const int HEAD_H = 48;
static const int CORE_SIZE = 20;

static SpriteTexture upload_rows(const char* const* rows, int width, int height) {
    static std::vector<Pixel> pixels;
    pixels.assign((size_t)(width * height), COL_NONE);

    for (int row = 0; row < height; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < width; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * width + col] = char_to_color(c);
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = width;
    frame.height = height;
    return sprite_upload(frame);
}

PrinterSpriteSet printer_sprites_load() {
    PrinterSpriteSet set = {};
    set.gantryTile = upload_rows(GANTRY_ROWS, GANTRY_W, GANTRY_H);
    set.head = upload_rows(HEAD_ROWS, HEAD_W, HEAD_H);
    set.core[(int)BossCoreFrame::Closed] = upload_rows(CORE_CLOSED_ROWS, CORE_SIZE, CORE_SIZE);
    set.core[(int)BossCoreFrame::Exposed] = upload_rows(CORE_EXPOSED_ROWS, CORE_SIZE, CORE_SIZE);
    set.core[(int)BossCoreFrame::Hit] = upload_rows(CORE_HIT_ROWS, CORE_SIZE, CORE_SIZE);
    set.gantryTileWidth = GANTRY_W;
    set.gantryTileHeight = GANTRY_H;
    set.headWidth = HEAD_W;
    set.headHeight = HEAD_H;
    set.coreSize = CORE_SIZE;
    return set;
}
