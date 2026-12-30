#include "boss_sprites.h"

#include <vector>

// Palette shared with the scaffold tiles / printer gantry: cold riveted steel,
// copper pipes, hazard yellow, ink cyan, reactor pink and lamp green.
static const Pixel BCOL_NONE      = { 0, 0, 0, 0 };
static const Pixel BCOL_OUTLINE   = { 14, 13, 22, 255 };
static const Pixel BCOL_DARK_MET  = { 52, 58, 76, 255 };
static const Pixel BCOL_MID_MET   = { 86, 94, 118, 255 };
static const Pixel BCOL_LIGHT_MET = { 130, 140, 168, 255 };
static const Pixel BCOL_HIGHLIGHT = { 184, 196, 222, 255 };
static const Pixel BCOL_SHEEN     = { 238, 244, 255, 255 };
static const Pixel BCOL_GROOVE    = { 28, 30, 42, 255 };
static const Pixel BCOL_BLACK     = { 16, 16, 24, 255 };
static const Pixel BCOL_DEEP      = { 8, 8, 14, 255 };
static const Pixel BCOL_COPPER_D  = { 104, 66, 42, 255 };
static const Pixel BCOL_COPPER_P  = { 150, 100, 62, 255 };
static const Pixel BCOL_COPPER_L  = { 196, 142, 86, 255 };
static const Pixel BCOL_COPPER_H  = { 242, 198, 132, 255 };
static const Pixel BCOL_HAZ_Y     = { 250, 210, 90, 255 };
static const Pixel BCOL_HAZ_Y2    = { 255, 236, 150, 255 };
static const Pixel BCOL_RED_DARK  = { 150, 44, 40, 255 };
static const Pixel BCOL_RED       = { 215, 70, 50, 255 };
static const Pixel BCOL_ORANGE    = { 255, 150, 50, 255 };
static const Pixel BCOL_INK_DEEP  = { 34, 120, 160, 255 };
static const Pixel BCOL_INK       = { 80, 220, 240, 255 };
static const Pixel BCOL_INK_HI    = { 205, 250, 255, 255 };
static const Pixel BCOL_GRN_DEEP  = { 52, 110, 60, 255 };
static const Pixel BCOL_GRN       = { 140, 220, 110, 255 };
static const Pixel BCOL_GRN_HI    = { 225, 255, 190, 255 };
static const Pixel BCOL_PNK_DEEP  = { 86, 32, 86, 255 };
static const Pixel BCOL_PNK       = { 196, 78, 196, 255 };
static const Pixel BCOL_PNK_HI    = { 255, 150, 245, 255 };
static const Pixel BCOL_AMBER     = { 255, 128, 44, 255 };

static Pixel boss_char_to_color(char c) {
    switch (c) {
        case '#': return BCOL_OUTLINE;
        case 'd': return BCOL_DARK_MET;
        case 'm': return BCOL_MID_MET;
        case 'l': return BCOL_LIGHT_MET;
        case 'h': return BCOL_HIGHLIGHT;
        case 'w': return BCOL_SHEEN;
        case 'o': return BCOL_GROOVE;
        case 'k': return BCOL_BLACK;
        case 'g': return BCOL_DEEP;
        case 'P': return BCOL_COPPER_P;
        case 'L': return BCOL_COPPER_L;
        case 'H': return BCOL_COPPER_H;
        case 'D': return BCOL_COPPER_D;
        case 'y': return BCOL_HAZ_Y;
        case 'Y': return BCOL_HAZ_Y2;
        case 'r': return BCOL_RED_DARK;
        case 'R': return BCOL_RED;
        case 'O': return BCOL_ORANGE;
        case 'c': return BCOL_INK;
        case 'C': return BCOL_INK_HI;
        case 'b': return BCOL_INK_DEEP;
        case 'e': return BCOL_GRN_DEEP;
        case 'E': return BCOL_GRN;
        case 'F': return BCOL_GRN_HI;
        case 'p': return BCOL_PNK_DEEP;
        case 'q': return BCOL_PNK;
        case 'Q': return BCOL_PNK_HI;
        case 'x': return BCOL_AMBER;
        default:  return BCOL_NONE;
    }
}

// clang-format off
static const char* GANTRY_TILE_ROWS[16] = {
    "hhhhhhhhhhhhhhhh",
    "llllllllllllllll",
    "dmmmmmmmmmmmmmmd",
    "dmwhmmmmmmmwhmmd",
    "dmhdmmmmmmmhdmmd",
    "dmmmmmmmmmmmmmmd",
    "dmmmlllllllmmmmd",
    "dmmmmmmmmmmmmmmd",
    "dmwhmmmmmmmwhmmd",
    "dmhdmmmmmmmhdmmd",
    "dmmmmmmmmmmmmmmd",
    "dmmmmmccmmmmmmmd",
    "dmmmmmCCmmmmmmmd",
    "dmmmmmccmmmmmmmd",
    "llllllllllllllll",
    "dddddddddddddddd",
};

static const char* TROLLEY_ROWS[14] = {
    "########################################",
    "#hhhhhhhhhhhhhhhhHLHLHLhhhhhhhhhhhhhhhh#",
    "#llllllllllllllllHLLLLLllllllllllllllll#",
    "#mmHLmmmmmmmmmmmmPDDDDDmmmmmmmmmmmmHLmm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmLDmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmykkyykkmmmmmmmmmmmmyykkyykmmmmmm#",
    "#mmmmmmkkyykkymmmmmmmmmmmmykkyykkmmmmmm#",
    "#mmmmmmkyykkyymmmmmmmmmmmmkkyykkymmmmmm#",
    "#mmHLmmyykkyykmmmmmmmmmmmmkyykkyymmHLmm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmLDmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#dddddddddddddddddddddddddddddddddddddd#",
    "########################################",
};

static const char* ROD_ROWS[12] = {
    "####",
    "#hm#",
    "#hm#",
    "#hm#",
    "#hm#",
    "#HP#",
    "#LD#",
    "#hm#",
    "#hm#",
    "#hm#",
    "#hm#",
    "####",
};

static const char* SPREADER_ROWS[8] = {
    "####################################",
    "#hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh#",
    "#llHLllllllllllHLHLHLllllllllllHLll#",
    "#mmLDmmmmmmmmmmHLLLLLmmmmmmmmmmLDmm#",
    "#mmmmmmmmmmmmmmPDDDDDmmmmmmmmmmmmmm#",
    "#mmHLmmmmmmmmmmmmmmmmmmmmmmmmmmHLmm#",
    "#ddLDddddddddddddddddddddddddddLDdd#",
    "####################################",
};

static const char* BRIDGE_ROWS[10] = {
    "################################################################",
    "#hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh#",
    "#llHLllllllllllllllllllllllllllllllllllllllllllllllllllllllHLll#",
    "#mmLDmmmkyykkyykkyykmmmmmmmHLHLHLHLHLmmmmmmmkyykkyykkyykmmmLDmm#",
    "#mmmmmmmyykkyykkyykkmmmmmmmHLLLLLHLLLmmmmmmmyykkyykkyykkmmmmmmm#",
    "#mmmmmmmykkyykkyykkymmmmmmmPDDDDDPDDDmmmmmmmykkyykkyykkymmmmmmm#",
    "#mmHLmmmkkyykkyykkyymmmmmmmmmmmmmmmmmmmmmmmmkkyykkyykkyymmmHLmm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmLDmm#",
    "#dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd#",
    "################################################################",
};

static const char* COLUMN_TILE_ROWS[12] = {
    "############",
    "#hhllllllll#",
    "#lmmmmmmmmd#",
    "#lmhmmmmmmd#",
    "#lmmmmmmmmd#",
    "#lLLHHHLLLd#",
    "#lPPPPPPPPd#",
    "#lmhmmmmmmd#",
    "#lmmmmmmmmd#",
    "#lmhmmmmmmd#",
    "#llllllllll#",
    "#dddddddddd#",
};

static const char* POINTER_HEAD_ROWS[44] = {
    ".......................##############.......................",
    ".......................#hhhhhhhhhhhh#.......................",
    ".......................#llHHLHLHHHll#.......................",
    ".......................#mmHLLLLLHLmm#.......................",
    ".......................#HLPDDDDDPDmHL.......................",
    ".......................#LDdddddddddLD.......................",
    "..########################################################..",
    "..#hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh#..",
    "..#llhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhll#..",
    "..#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#..",
    "..#mmHLHLHLHLHLHLHLHLHLHLHLH#####HLHLHLHLHLHLHLHLHLHLHLmm#..",
    "..#mmHLLLLLHLLLLLHLLLLHLLL#hhhhhhh#HLLHLLHLLLLLHLLLLLHLmm#..",
    "..#mHLDDDDDPDDDDDPDDDDLD##hhlllllhh##DLDDPDDDDDPDDDDDPDHL#..",
    "..#mLDmmmmmmmmmmmmmmmmm#hhlllldllllhh#mmmmmmmmmmmmmmmmmLD#..",
    "..#mmmmggggggggggmmmmmm#hlldddLdddllh#mmmmmggggggggggmmmm#..",
    "..#mmmmoooooooooommmmm#hlldLLL#LLLdllh#mmmmoooooooooommmm#..",
    "..#mmmmmmmmmmmmmmmmmmmhhldLL#rrr#LLdlhhmmmmmmmmmmmmmmmmmm#..",
    "..#mmmmggggggggggmmmm#hlldL#wrRrr#Ldllh#mmmggggggggggmmmm#..",
    "..#mmmmoooooooooommmm#hlldLrrORRrrLdllh#mmmoooooooooommmm#..",
    "..#mmmmmmmmmmmmmmmmmm#hldL#rRRRRRr#Ldlh#mmmmmmmmmmmmmmmmm#..",
    "..#mmmmggggggggggmmmm#hlldLrrRRRrrLdllh#mmmggggggggggmmmm#..",
    "..#mmmmoooooooooommmm#hlldL#rrRrr#Ldllh#mmmoooooooooommmm#..",
    "..#mmmmmmmmmmmmmmmmmmmhhldLL#rrr#LLdlhhmmmmmmmmmmmmmmmmmm#..",
    "..#mmmmggggggggggmmmmm#hlldLLL#LLLdllh#mmmmggggggggggmmmm#..",
    "..#mmmmoooooooooommmmmm#hlldddLdddllh#mmmmmoooooooooommmm#..",
    "..#mmmmmmmmmmmmmmmmmmmm#hhlllldllllhh#mmmmmmmmmmmmmmmmmmm#..",
    "..#mmmmmEmmymmRmmmmmmmmm##hhlllllhh##mmmmmmmmEmmymmcmmmmm#..",
    "..#mmmmm#mm#mm#mmmmmmmHLmm#hhhhhhh#mmmHLmmmmm#mm#mm#mmmmm#..",
    "..#mmykkyykkyykkyykkyyLDyykk#####ykkyyLDyykkyykkyykkyykmm#..",
    "..#ddkkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkdd#..",
    "..##HLyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyHL#..",
    "....LD.................................................LD...",
    "......################################################......",
    "......#hHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHh#......",
    "......#dHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLd#......",
    "......##PDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPD##......",
    "........ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..........",
    "........ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..........",
    "........ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..........",
    "........ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..ll..........",
    "........hl..hl..hl..hl..hl..hl..hl..hl..hl..hl..hl..........",
    "............................................................",
    "............cb..........cb..........cb..........cb..........",
    "............................................................",
};

static const char* MORTAR_POD_ROWS[60] = {
    "......................############......................",
    "......................#hHHLHLHHHh#......................",
    "......................#lHLLLLLHLl#......................",
    "......................#HLDDDDDPDHL......................",
    "......................#LDdddddddLD......................",
    "..............############################..............",
    "..............#hHHLHLHHHLHLHHHLHLHHHLHLHh#..............",
    "..............#lHLLLLLHLLLLLHLLLLLHLLLLLl#..............",
    "..............#dPDDDDDPDDDDDPDDDDDPDDDDDd#..............",
    "........########################################........",
    ".......hhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhh.......",
    "......lllHLllllllHLlllllllllllllllllllHLllllllHLll......",
    ".....#mmmLDmmmmmmLDmmmmmmmmmmmmmmmmmmmLDmmmmmmLDmm#.....",
    ".....#mmHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHmm#.....",
    ".....#mmHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLmm#.....",
    ".....#mmPDDDDDPDDDDDPDDDD#######PDDDDDPDDDDDPDDDmm#.....",
    ".....#mmmmmmmmmmmmmmmmm##hhhhhhh##mmmmmmmmmmmmmmmm#.....",
    ".....#mmgggggggmmmmmmm##hhdddddhh##mmmmmmgggggggmm#.....",
    ".....#mmooooooommmmmm#hhddoooooddhh#mmmmmooooooomm#.....",
    "###########mmmmmmmmm##hddooddkooddh##mmmmmmmmmmmmm#.....",
    "#HLHLHLHLH#ggggmmmmm#hddokkddkkkoddh#mmmmgggggggmm#.....",
    "#HLLLLLHLL#oooommmm#hhdokkkddkkkkodhh#mmmoooooo#########",
    "#PDDDDDPDD#mmmmmmmm#hdookkkdlkkkkoodh#mmmmmmmmm#HHLHLHHL",
    "#mymmymmym#ggggmmmm#hdoddddhlldddkodh#mmmgggggg#HLLLLLH#",
    "#mYmmYmmYm#oooommmm#hdodddlllllddkodh#mmmoooooo#PDDDDDP#",
    "#mymmymmym#mmmmmmmm#hdokkkklllkkkkodh#mmmmmmmmm#HLLPPDD#",
    "#mrmmrmmrHLLLggmmmm#hdookkkdlkkkkoodh#mmmgggggg#HLLPPDD#",
    "#mrmmrmmrLLPLoommmm#hhdokkkddkkkkodhh#mmmoooooo#HLLPPDD#",
    "#mrmmrmmrLLLLmmmmmmm#hddokkddkkkoddh#mmmmmmmmmm#HLLPPDD#",
    "#mrmmrmmrm#mmmmmmmmm##hddookkkooddh##mmmmmmmmmm#HLLPPDD#",
    "#mRmmRmmRm#mmmmmmmmmm#hhddoooooddhh#mmmmmmmmmmm#HLLPPDD#",
    "#mRmmRmmRm#mmmmmmmmmmm##hhdddddhh##mmmmmmmmmmmH#HLLPPDD#",
    "#mRmmRmmRm#mmmmmmmmmmmm##hhhhhhh##mmmmmmmmmmmmL#HLLPPDD#",
    "#mRmmRmmRm#yykkyykkyykkyykkyykkyykkyykkyykkyykk#HLLPPDD#",
    "#mmmmmmmmm#ykkyykkyykkyykkyykkyykkyykkyykkyykky#HLLPPDD#",
    "#HLHLHLHLH#kkyykkyykkyykkyykkyykkyykkyykkyykkyy#HHLHLHHL",
    "#HLLLLLHLL#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#HLLLLLH#",
    "#PDDDDDPDD#dddddddddddddddddddddddddddddddddddddPDDDDDP.",
    "################################################........",
    "..........####################################..........",
    "..........#hhHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLhh#..........",
    "..........#llHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLll#..........",
    "..........#mmPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDmm#..........",
    "..........#dddddddddddddddddddddddddddddddddd#..........",
    "..........####################################..........",
    "...................##################...................",
    "...................#hhhhhhhhhhhhhhhh#...................",
    "...................#hyykkyykkyykkyyl#...................",
    "...................#hykkyykkyykkyykm#...................",
    "...................#hllmmmmmmmmmddmm#...................",
    "...................#hllmmmmmmmmmddmm#...................",
    "...................#HHLHLHHHLHLHHHLH#...................",
    "...................#HLLLLLHLLLLLHLLL#...................",
    "...................#PDDDDDPDDDDDPDDD#...................",
    "...................#hllmmmmmmmmmddmm#...................",
    "...................#hllmmmmmmmmmddmm#...................",
    "................########################................",
    "................#HLHLHLHLggggggHLHLHLHL#................",
    "................#HLLLLLHLgkkkkgLLLLHLLL#................",
    "................#PDDDDDPDDDDDPDDDDDPDDD#................",
};

static const char* BORG_CUBE_ROWS[52] = {
    "....................################....................",
    "....................#hHHLHLHHHLHLHh#....................",
    "....................#lHLLLLLHLLLLLl#....................",
    "....................#HLDDDDDPDDDDDHL....................",
    "....................#LDdddddddddddLD....................",
    "....................################....................",
    ".............##############################.............",
    "............hhllllllllllllllllllllllllllllhh............",
    "...........llmmemmmmemmmmemmmmemmmmemmmmemmll...........",
    "..........#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#..........",
    "..........#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#..........",
    "..........#dddddddddddddddddddddddddddddddddd#..........",
    "..........####################################..........",
    "....################################################....",
    "....#hhllllllllllllllllllllllllllllllllllllllllllhh#....",
    "....#mmllllellllllElllllelllllllelllllEllllllelllgg#....",
    "....#mmmmmmmmmmmmmmmmmmmmm#####mmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmHLmmmmmmmmmmmmmm###mmm###mmmmmmmmmmmmHLmmgg#....",
    "....#mmmLemmmmmmmmmmmm##mmmdddmmm##mmmmmmmmmmLemmgg#....",
    "....#mmmmemmmmmmmmmmm##mddddgddddm##mmmmmmmmmmemmgg#....",
    "....#mmHLemmmkkkkkkk##mddgggggggddm##kkkkkkmmmemHLg#....",
    "....#mmLDemmkkkkkkkk#mddggkkkkkggddm#kkkkkkkmmemLDg#....",
    "....#mmmmemmkkkkkkk#mddggkkkekkkggddm#kkkkkkmmemmgg#....",
    "....#mmmmemmkkEkkkk#mdggkkkkekkkkggdm#kkkekkmmemmgg#....",
    "....#mmmmemmkkkkkk##mdgkkkkkekkkkkgdm##kkkkkmmemmgg#....",
    "....#mmmmemmkkkkkk#mddgkkkkFEEkkkkgddm#kkkkkmmemmgg#....",
    "....#mmmmemmmmmmmm#mdggkeeeEEEeeekggdm#mmmmmmmemmgg#....",
    "....#mmHLemmmmmmmm#mddgkkkkEEgkkkkgddm#mmmmmmmemHLg#....",
    "....#mmLDemmmmmmmm##mdgkkkkkekkkkkgdm##mmmmmmmemLDg#....",
    "....#mmmmemmmkkkkkk#mdggkkkkekkkkggdm#kkkkkmmmemmgg#....",
    "....#mmmmemmkkkkkkk#mddggkkkekkkggddm#kkkkkkmmemmgg#....",
    "....#mmmmemmkkkkkkkk#mddggkkkkkggddm#kkkkkkkmmemmgg#....",
    "....#mmmgggmkkEkkkkk##mddgggggggddm##kkkkekkmmemmgg#....",
    "....#mmmkkkmkkkkkkkkk##mddddgddddm##kkkkkkkkmmemmgg#....",
    "....#mmHLemmkkkkkkkkkk##mmmdddmmm##kkkkkkkkkmmemHLg#....",
    "....#mmLDggmkkkkkkkkkkkm###mmm###kkkkkkkkkkkmmemLDg#....",
    "....#mmmkkkmmmmmmmmmmmmmmm#####mmmmmmmmmmmmmmmemmgg#....",
    "....#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmgggmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmkkkmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#mmmHLmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmHLmmgg#....",
    "....#mykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyg#....",
    "....#mkkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyyg#....",
    "....#mkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykg#....",
    "....#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgg#....",
    "....#dddddddddddddddddddddddddddddddddddddddddddddd#....",
    "....################################################....",
    "..............P..L.....................L..P.............",
    "..............D..P.....................P..D.............",
    "..............e..e.....................e..e.............",
};

static const char* JOINT_ROWS[8] = {
    "########",
    "#HLLLLD#",
    "#LHHLLD#",
    "#LHLDPD#",
    "#LLPDPD#",
    "#LPPPDP#",
    "#PDDDDP#",
    "########",
};

// clang-format on

static SpriteTexture upload_rows(const char* const* rows, int width, int height) {
    std::vector<Pixel> pixels((size_t)width * (size_t)height, BCOL_NONE);
    for (int row = 0; row < height; row++) {
        const char* line = rows[row];
        for (int col = 0; col < width && line[col] != '\0'; col++) {
            pixels[(size_t)row * (size_t)width + (size_t)col] = boss_char_to_color(line[col]);
        }
    }
    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = width;
    frame.height = height;
    return sprite_upload(frame);
}

static BossSpriteSet load_boss_sprites() {
    BossSpriteSet set = {};
    set.gantryTile = upload_rows(GANTRY_TILE_ROWS, 16, 16);
    set.trolley = upload_rows(TROLLEY_ROWS, 40, 14);
    set.rod = upload_rows(ROD_ROWS, 4, 12);
    set.spreader = upload_rows(SPREADER_ROWS, 36, 8);
    set.bridge = upload_rows(BRIDGE_ROWS, 64, 10);
    set.columnTile = upload_rows(COLUMN_TILE_ROWS, 12, 12);
    set.pointerHead = upload_rows(POINTER_HEAD_ROWS, 60, 44);
    set.mortarPod = upload_rows(MORTAR_POD_ROWS, 56, 60);
    set.borgCube = upload_rows(BORG_CUBE_ROWS, 56, 52);
    set.joint = upload_rows(JOINT_ROWS, 8, 8);

    set.gantryTileWidth = 16; set.gantryTileHeight = 16;
    set.trolleyWidth = 40; set.trolleyHeight = 14;
    set.rodWidth = 4; set.rodHeight = 12;
    set.spreaderWidth = 36; set.spreaderHeight = 8;
    set.bridgeWidth = 64; set.bridgeHeight = 10;
    set.columnTileWidth = 12; set.columnTileHeight = 12;
    set.pointerHeadWidth = 60; set.pointerHeadHeight = 44;
    set.mortarPodWidth = 56; set.mortarPodHeight = 60;
    set.borgCubeWidth = 56; set.borgCubeHeight = 52;
    set.jointWidth = 8; set.jointHeight = 8;
    return set;
}

const BossSpriteSet& boss_sprites_get() {
    static const BossSpriteSet set = load_boss_sprites();
    return set;
}
