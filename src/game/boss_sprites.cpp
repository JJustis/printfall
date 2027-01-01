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

static const char* EMBOSS_PRESS_ROWS[42] = {
    "########################################################################################",
    "#hhhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhwwhhh#",
    "#llllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllll#",
    "#mmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmmmmmwmmm#",
    "#mmHLmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmHLmmm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmLDmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#######mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHL#HhhhhhhhH#LHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHmmm#",
    "#mmmHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLL##hhdddddddhh##HLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLmmm#",
    "#mmmkkyykkyykkyDPDDDDDPDDDDDPDDDDDPD##hdddddldddddh##DDDDDPDDDDDPDDDDDPDDkyykkyykkyymmm#",
    "#mmmkyykkyykkyymmmmmmmmmmmmmmmmmmmm##hdddllllllldddh##mmmmmmmmmmmmmmmmmmmyykkyykkyykmmm#",
    "#mmmyykkyykkyykmmmmmmmmmmmmmmmmmmmm#hddlllmmmmmlllddh#mmmmmmmmmmmmmmmmmmmykkyykkyykkmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#hddllmm#####mmllddh#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmHhddlmm#LLLLL#mmlddhLmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#hddllm#LPPPPPL#mllddh#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmgggggggggggggmmmmmmmmmmmmmm#hddlm#LPP###PPL#mlddh#mmmmmmmmmmmmmgggggggggggggmmmmm#",
    "#mmmmmooooooooooooommmmmmmmmmmmmm#hddlm#LPYwHH#PL#mlddh#mmmmmmmmmmmmmooooooooooooommmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#hdllm#LP#HHH#PL#mlldh#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmgggggggggggggmmmmmmmmmmmmmm#hddlm#LP#HHH#PL#mlddh#mmmmmmmmmmmmmgggggggggggggmmmmm#",
    "#mmmmmooooooooooooommmmmmmmmmmmmm#hddlm#LPP###PPL#mlddh#mmmmmmmmmmmmmooooooooooooommmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#hddllm#LPPPPPL#mllddh#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmgggggggggggggmmmmmmmmmmmmmmmHhddlmm#LLLLL#DmlddhLmmmmmmmmmmmmmmgggggggggggggmmmmm#",
    "#mmmmmooooooooooooommmmmmmmmmmmmmm#hddllmm#####mmllddh#mmmmmmmmmmmmmmooooooooooooommmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#hddlllmmmmmlllddh#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmHLmgggggggggggggmmmmmmmmmmmmmmmm##hdddllllllldddh##mmmmmmmmmmmmmmmgggggggggggggHLmmm#",
    "#mmLDmooooooooooooommmmmmmmmmmmmmmmm##hdddddldddddh##mmmmmmmmmmmmmmmmoooooooooooooLDmmm#",
    "#mmmHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHL##hhdddddddhh##HHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHmmm#",
    "#mmmHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLL#HhhhhhhhL#LLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLmmm#",
    "#mmmPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDP#######DDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDmmm#",
    "#mmmkkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyymmm#",
    "#mmmkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykmmm#",
    "#mmmyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkmmm#",
    "#mmmykkyykwlllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllhlkyykkymmm#",
    "#mmmmmmmmmm##################################################################mmmmmmmmmm#",
    "#mmmmmmmmmm#oooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooo#mmmmmmmmmm#",
    "#mmmmmmmmmm#kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk#mmmmmmmmmm#",
    "#mmmmmmmmmm#kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk#mmmmmmmmmm#",
    "#mmmmmhmmmm#kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk#mmmmmmhmmm#",
    "#mmmmmmmmmm#kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk#mmmmmmmmmm#",
    "#dddddddddd#kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk#dddddddddd#",
    "########################################################################################",
};

static const char* HYDRA_MANIFOLD_ROWS[16] = {
    "##########################################################################################################",
    "#hHLwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhh########hhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhwhhhhhhHLh#",
    "#lLDlllllllllllllllllllllllllllllllllllllllllllll#ddCcdd#lllllllllllllllllllllllllllllllllllllllllllllLDl#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#dddddd#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmHLmmmmmmmmmmmmmHLmmmmmmmmmmmmmHLm########mmmmHLmmmmmmmmmmmmmHLmmmmmmmmmmmmmHLmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmLDmmmmmmmmmmmmmLDmmmmmmmmmmmmmLDmmmmmmmmmmmmmLDmmmmmmmmmmmmmLDmmmmmmmmmmmmmLDmmmmmmmmmmmm#",
    "#mHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHm#",
    "#mHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLm#",
    "#mPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mHLkyykkyykmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmykkyykkyHLm#",
    "#mLDyykkyykkmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmkkyykkyyLDm#",
    "#mkyykkyykkymmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmkyykkyykkym#",
    "#dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd#",
    "##########################################################################################################",
};

static const char* HYDRA_TANK_ROWS[36] = {
    "....................................",
    "............############............",
    "..........###hhhhhhhhhh###..........",
    "........##hhhllllllHLllhhh##........",
    ".......##hhlHLlllllDlllllhh##.......",
    "......#hhlllDl########llllmhd#......",
    ".....#hhlllhhlmmhhlmmmhhlm###l#.....",
    "....#hhlll#ddlmlddlmmmddl#whh#d#....",
    "...##hlll#mddlllddlmmmddl#hhh#d##...",
    "...#hlHL#mmddlllddlmmmddl#hhh#md#...",
    "..#hhlD#mmlddlllddlmmmddld###lmdd#..",
    "..#hlllmmllddllmddlmmmddlddddlmmd#..",
    ".##hll#mlllddlmmddlmmmddlddddlmHL##.",
    ".#hlllmmlllddlmmd##mmmddlddddlmDmd#.",
    ".#hll#mmlllddlm##dd##dddlddddl#mmd#.",
    ".#hll#mllllddl#ddlldd#ddlddddl#mmd#.",
    ".#LLL#HLLLLLHL#dlrrld#LLHLLLLL#LLL#.",
    ".#LLL#HLLLLLH#dloRRold#LHLLLLL#LLL#.",
    ".#DDD#PDDDDDP#dloooold#DPDDDDD#DDD#.",
    ".#hll#mmmmmddl#dloold#ddlddddl#mHL#.",
    ".#hll#mmmmmddl#ddlldd#ddlddddl#mDd#.",
    ".#hll#mmmmmddld##dd##dddlddddl#mmd#.",
    ".#hlllmmmmmddlddd##dddddlddddlmmmd#.",
    ".##hHL#mmmmddlddddldddddlddddlmmd##.",
    "..#hDllmmmmddlddddldddddlddddlmmd#..",
    "..#hhlm#mmdddlddddldddddlddddlmdd#..",
    "...#hmmm#ddddlddddldddddlddddlLd#...",
    "...##hmmm#dddlddddldddddld#ddld##...",
    "....#ddmmm#ddlddddldddddl#mddld#....",
    ".....#ddmHLddlddddldddddlmmddl#.....",
    "......#ddDmmmm########mmmmmdd#......",
    ".......##ddmmmmmmmmmmmmHLdd##.......",
    "........##dddmmmHLmmmmmDdd##........",
    "..........###dddDdddddd###..........",
    "............############............",
    "....................................",
};

static const char* HYDRA_TANK_OPEN_ROWS[36] = {
    "....................................",
    "............############............",
    "..........###hhhhhhhhhh###..........",
    "........##hhhllllllHLllhhh##........",
    ".......##hhlHLll##lddllllhh##.......",
    "......#hhlllD##kkkddd##lllmhd#......",
    ".....#hhlllddkkkooookkkk#mHLdd#.....",
    "....#hhll#dddooooooooooklddmmdd#....",
    "...##hll#kkooooooppoooooddd#mmd##...",
    "...#hlH#kkooooppppppppooookk#mmd#...",
    "..#hhlD#koooppqqqqqqqqppoook#mmdd#..",
    "..#hll#koooppqqqqQQqqqqppoook#mmd#..",
    ".##hllddooppqwwQFQQQQQqqppookkmHL##.",
    ".#hlldddoopqqwQFQQQQQQQqqpoook#Dmd#.",
    ".#hll#koopqqQQQQQQQQQppQqqpolddmmd#.",
    ".#hllkkoopqqEQQQQQQQQQQQqqpodddmmd#.",
    ".#hH#kooopqqQQQQQQQQQQQQqqpoook#md#.",
    ".#hD#kooppqQQQQQQQQQQQQQQqppook#md#.",
    ".#hl#kooppqQQQQQQQQQQQQQQqppook#md#.",
    ".#hl#lddopqqQQQQQQQQQQQQqqpoook#HL#.",
    ".#hlldddopqqQQQQQQQQQQQppqpookkmDd#.",
    ".#hll#koopqqQppQQQQQQQQQqqpolddmmd#.",
    ".#hll#kooopqqQQQQQQQQqQqqpoodddmmd#.",
    ".##hHLkkooppqqQQQQQQQQqqppookkmmd##.",
    "..#hDl#koooppqqqqQQppqqppoook#mmd#..",
    "..#hhlm#koooppqqqqqqqqppoook#mmdd#..",
    "...#hmm#klddooppppppppooookk#HLd#...",
    "...##hmm#dddoooooppoooolddk#mDd##...",
    "....#ddmm##kkooooooooooddd#mmdd#....",
    ".....#ddmHL#kkklddookkkk#mmmdd#.....",
    "......#ddDmmm##dddkkk##mmmmdd#......",
    ".......##ddmmmmm####mmmHLdd##.......",
    "........##dddmmmHLmmmmmDdd##........",
    "..........###dddDdddddd###..........",
    "............############............",
    "....................................",
};

static const char* HYDRA_POD_ROWS[30] = {
    "..........##########..........",
    "..........#hHLhhLHh#..........",
    "..........#mm#####m#..........",
    "..........###hhhhh###.........",
    ".........#hhhhlllhhhh#........",
    "........#hhlllllllllhh#.......",
    ".......#hhlllllllllmmdd#......",
    "......#hhHLlllllllmmmHLd#.....",
    ".....#hhlllllllllmmmmmmdd#....",
    ".....#hllllll#####mmmmmmd#....",
    ".....#hlllll#ddddd#mmmmmd#....",
    "....#HLLLLH#ddllldd#HLLLLH#...",
    "....#HLLLLH#dlqQold#HLLLLH#...",
    "....#PDDDDP#dlpqold#PDDDDP#...",
    "....#hlllll#dlooold#mmmmmd#...",
    "....#gggglm#ddllldd#mggggd#...",
    ".....#hlykmm#ddddd#mmykmd#....",
    ".....gggkymmm#####mmmkygg#....",
    ".....#hhmmmmmmmmmmmmmmHLd#....",
    "......#hdHLmmmmmmmmmmmdd#.....",
    ".......#ddmmmmmmmmmmmdd#......",
    "........#ddmmmmmmmmmdd#.......",
    ".........#ddddmmmdddd#........",
    ".........####ddddd###.........",
    ".........#DDP#####DD#.........",
    ".........#hlmmmmmmdd#.........",
    ".........#kookkkkook#.........",
    ".........#kkkkkkkkkk#.........",
    ".........#hlmmmmmmdd#.........",
    ".........############.........",
};

static const char* SHRED_RAIL_ROWS[9] = {
    "################",
    "#hhwhhwhhwhhwhh#",
    "#lHLlllllllHLll#",
    "#mLDmmmmmmmLDmm#",
    "#dddddddddddddd#",
    "#mmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmm#",
    "#dddddddddddddd#",
    "################",
};

static const char* SHRED_TROLLEY_ROWS[10] = {
    "################################################",
    "#hhwhhwhhwhhwhhhhhhhhhhhhhhhhhhhhhhwhhwhhwhhwhh#",
    "#lllllllllllHLlllllllllllllllllllllHLllllllllll#",
    "#mmmmmmmmmmmLDHHLHLHHHLHLHHHLHLHHHmLDmmmmmmmmmm#",
    "#mmmmmmmmmmmmmHLLLLLHLLLLLHLLLLLHLmmmmmmmmmmmmm#",
    "#mkyykkyykkmmmPDDDDDPDDDDDPDDDDDPDmmmkkyykkyykm#",
    "#myyk##############mmmmmmmmmm##############ykkm#",
    "#mykk#ohoowoohoolo#mmmmmmmmmm#ohoowoohoolo#kkym#",
    "#dddd##############dddddddddd##############dddd#",
    "################################################",
};

static const char* SHRED_CARRIAGE_ROWS[38] = {
    "######################################################################",
    "#hhhwhhhwhhhhhhhwhhhw#mmmmmmmmmmmmmmmmmmmmmmmmmm#hhhwhhhwhhhhhhhwhhhh#",
    "#llllllllllllllllllll#dHLddddddddddddddddddddHLd#llllllllllllllllllll#",
    "#mmHLmmmmmmmmmmmmmmmm#dLDddddddddddddddddddddLDd#mmmmmmmmmmmmmmmmHLmm#",
    "#mmLDmmmmmmmmmmmmmmmm############################mmmmmmmmmmmmmmmmLDmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLHLmm#",
    "#mmHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLHLLLmm#",
    "#mmPDDDDDPDDDDDP######DDDDDPDDDDDPDDDDDPDDDDDPDD######DDDPDDDDDPDDDmm#",
    "#mmmmmmmmmmmmmmm#mmmm#mmmmmmmmmmmmmmmmmmmmmmmmmm#mmmm#mmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmyykkyykkymmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmykkyykkyymmm#",
    "#mmmykkyykkyymmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmkkyykkyykmmm#",
    "#mmmkkyykkyykmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmkyykkyykkmmm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmgggggggggmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmgggggggggmmm#",
    "#mmmooooooooommm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmooooooooommm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmgggggggggmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmgggggggggmmm#",
    "#mmmooooooooommm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmooooooooommm#",
    "#mmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmmmmmmmmmmmmm#dddd#mmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmm######mmmmmmmmmmmmmmmmmmmmmmmmmm######mmmmmmmmmmmmmmm#",
    "#mmmgggggggggmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmgggggggggmmm#",
    "#mmmooooooooommmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmooooooooommm#",
    "#mmHLmmmmmmmmmmmmmmmwmmmmmwmmmmmwmmmmmwmmmmmwmmmmmwmmmmmmmmmmmmmmHLmm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmLDmm#",
    "#mmkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykmm#",
    "#mmyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkmm#",
    "#mmykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkymm#",
    "#mmkkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyykkyymm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd#",
    "######################################################################",
    "######################################################################",
};

static const char* SHRED_CORE_ROWS[28] = {
    "##################################",
    "#hhwhhwhhwhhwhhwhhwhhwhhwhhwhhwhh#",
    "#llllllllllllllllllllllllllllllll#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mHHLHLHHHLHLHHHLHLHHHLHLHHHLHLHm#",
    "#mHLLLLLHLLLLLHLLLLLHLLLLLHLLLLLm#",
    "#mPDDDDDPDDDDDPDDDDDPDDDDDPDDDDDm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mmmmmmmm################mmmmmmmm#",
    "#mgggggmm#kkkkkkkkkkkkkk#mmgggggm#",
    "#mooooomm#oooooooooooooo#mmooooom#",
    "#mmmmmmmm#oooooooooooooo#mmmmmmmm#",
    "#mgggggmm#oooooooooooooo#mmgggggm#",
    "#mooooomm#oooooooooooooo#mmooooom#",
    "#mmmmmmmm#oooooooooooooo#mmmmmmmm#",
    "#mgggggmm#oooooooooooooo#mmgggggm#",
    "#mooooomm#kkkkkkkkkkkkkk#mmooooom#",
    "#mmmmmmmm################mmmmmmmm#",
    "#mgggggmmmmmmmmmmmmmmmmmmmmgggggm#",
    "#mooooommmmmmmmmmmmmmmmmmmmooooom#",
    "#mmHLmmmmmmmmmmmmmmmmmmmmmmmmmHLm#",
    "#mmLDmmmmmmmmmmmmmmmmmmmmmmmmmLDm#",
    "#mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#",
    "#mykkyykkyykkyykkyykkyykkyykkyykm#",
    "#mkkyykkyykkyykkyykkyykkyykkyykkm#",
    "#mkyykkyykkyykkyykkyykkyykkyykkym#",
    "#dyykkyykkyykkyykkyykkyykkyykkyyd#",
    "##################################",
};

static const char* SHRED_CORE_OPEN_ROWS[28] = {
    "##################################",
    "#hhwhhwhhwhhwhhwlhwhhwhhwhhwhhwhh#",
    "#llllllllllll###d#####lllllllllll#",
    "#mmmmmrmmmm###kk#kkkk##lmmmrmmmmm#",
    "#mmmmOmmmml#kkrrrrrrrkkd#mmmmxmmm#",
    "#mmmxmmmm#dkrrrrRRRrrrr#k#mmmmOmm#",
    "#mmmmmmm#k#rrRRRRRRRRRrrkk#mmmmmm#",
    "#mmmmmm#kkrrRRRROOORRRRrrkk#mmmmm#",
    "#mmmmmm#krrRRROOOOOOORRRrrklmmmmm#",
    "#mmmmm#kkrRROOOOyyyOOOORRrkd#mmmm#",
    "#mmmmmlkrrRROOyyyyyyyOORRrr##mmmm#",
    "#mmmmmdkrRROOyyyYYYyyyOORRrk#mmmm#",
    "#mmmm##krRROOyyYYwYYyyOORRrkk#mmm#",
    "#mmmm#kkrRROOyyYwwwYyyOORRrkk#mmm#",
    "#mmmm#kkrRROOyyYwwwYyyOORRrkk#mmm#",
    "#mmmm#kkrRROOyyYYwYYyyOORRrkl#mmm#",
    "#mmmmm#krRROOyyyYYYyyyOORRrkdmmmm#",
    "#mmmmm#lrrRROOyyyyyyyOORRrrk#mmmm#",
    "#mmmmm#dkrRROOOOyyyOOOORRrkk#mmmm#",
    "#mmmmmm#krrRRROOOOOOORRRrrk#mmmmm#",
    "#mmmmmm#kkrrRRRROOORRRRrrkk#mmmmm#",
    "#mmmmmmm#kkrrRRRRRRRRRrrlk#mmmmmm#",
    "#mmmmxmmm#klrrrrRRRrrrrkd#mmOmmmm#",
    "#mykkyykkyykkyykkyykkyykkyykkyykm#",
    "#mkkyykkyykkyykkyykkyykkyykkyykkm#",
    "#mkyykkyykkyykkyykkyykkyykkyykkym#",
    "#dyykkyykkyykkyykkyykkyykkyykkyyd#",
    "##################################",
};

static const char* SHRED_BLADE_ROWS[54] = {
    "......................................................",
    "..........................##..........................",
    ".........................#ll#.........................",
    "........................#llll#........................",
    ".......................#llllll#.......................",
    "......................#llllllll#......................",
    "...........######.....#llllllll#.....######...........",
    "...........#lllll###.#mmllllllmm#.###lllll#...........",
    "...........#llllllmm##############mmllllll#...........",
    "...........#llllllm####hhhhhhhh####mllllll#...........",
    "...........#lllll###hhhhhhhhhhhhhh###lllll#...........",
    "...........#lll###hhhhhddddddddhhhhh###lll#...........",
    "...........#ll###hhhddddllllllddddhhh###ll#...........",
    "...........#m##hhhdddlllllllllllldddhhh##m#...........",
    "...........###hddddllllllllllllllllddddl###...........",
    ".........####hdkkdlllllddddddddllllmdkkdl####.........",
    "......###mm##hdkkkllldddd####ddddlmmkkkdl##mm###......",
    "....##lllm##hhddkdlldd##########ddmmdkddll##mlll##....",
    "..##llllll#hhddllldd##############ddmmmddll#llllll##..",
    "..#llllll##hhdlllld################dmmmmdll##llllll#..",
    "..##lllll#hhddllld#######HHHH#######dmmmddll#lllll##..",
    "...#llll##hhdllldd#####HHPPPPHH#####ddmmmdll##llll#...",
    "....#lll##hhdllld#####HPPP##PPPL#####dmmmdll##lll#....",
    "....#lll#hhddlldd####HPP######PDL####ddmmddll#lll#....",
    ".....#mm#hhdllldd####HP#wLLLL##DL####ddmmmdll#mm#.....",
    "......#m#hhdllld####HPP#LL##PP#DDL####dmmmdll#m#......",
    ".......##hhdllld####HP##L####P##DL####dmmmdll##.......",
    ".......##hhdllld####HP##L####P##DL####dmmmdll##.......",
    "......#m#hhdllld####HPP#LP##PP#DDL####dmmmdll#m#......",
    ".....#mm#hhdllldd####HP##PPPP##DL####ddmmmdll#mm#.....",
    "....#lll#hhddlldd####HPP######DDL####ddmmddll#lll#....",
    "....#lll##hhdllld#####LDDD##DDDL#####dmmmdll##lll#....",
    "...#llll##hhdllldd#####LLDDDDLL#####ddmmmdll##llll#...",
    "..##lllll#hhddllld#######LLLL#######dmmmddll#lllll##..",
    "..#llllll##hhdllmmd################dmmmmdll##llllll#..",
    "..##llllll#hhddmmmdd##############ddmmmddll#llllll##..",
    "....##lllm##hhddkdmmdd##########ddmmdkddll##mlll##....",
    "......###mm##hdkkkmmmdddd####ddddmmmkkkdl##mm###......",
    ".........####hdkkdmmmmmddddddddmmmmmdkkdl####.........",
    "...........###lddddmmmmmmmmmmmmmmmmddddl###...........",
    "...........#m##llldddmmmmmmmmmmmmdddlll##m#...........",
    "...........#ll###lllddddmmmmmmddddlll###ll#...........",
    "...........#lll###lllllddddddddlllll###lll#...........",
    "...........#lllll###llllllllllllll###lllll#...........",
    "...........#llllllm####llllllll####mllllll#...........",
    "...........#llllllmm##############mmllllll#...........",
    "...........#lllll###.#mmllllllmm#.###lllll#...........",
    "...........######.....#llllllll#.....######...........",
    "......................#llllllll#......................",
    ".......................#llllll#.......................",
    "........................#llll#........................",
    ".........................#ll#.........................",
    "..........................##..........................",
    "......................................................",
};

static const char* SHRED_SHOT_ROWS[10] = {
    "....##....",
    "...#ll#...",
    "####hh####",
    "##hhddll##",
    ".#hdDDdl#.",
    ".#hdDDdl#.",
    "##hlddll##",
    "####ll####",
    "...#ll#...",
    "....##....",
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
    set.embossPress = upload_rows(EMBOSS_PRESS_ROWS, 88, 42);
    set.hydraManifold = upload_rows(HYDRA_MANIFOLD_ROWS, 106, 16);
    set.hydraTank = upload_rows(HYDRA_TANK_ROWS, 36, 36);
    set.hydraTankOpen = upload_rows(HYDRA_TANK_OPEN_ROWS, 36, 36);
    set.hydraPod = upload_rows(HYDRA_POD_ROWS, 30, 30);
    set.shredRail = upload_rows(SHRED_RAIL_ROWS, 16, 9);
    set.shredTrolley = upload_rows(SHRED_TROLLEY_ROWS, 48, 10);
    set.shredCarriage = upload_rows(SHRED_CARRIAGE_ROWS, 70, 38);
    set.shredCore = upload_rows(SHRED_CORE_ROWS, 34, 28);
    set.shredCoreOpen = upload_rows(SHRED_CORE_OPEN_ROWS, 34, 28);
    set.shredBlade = upload_rows(SHRED_BLADE_ROWS, 54, 54);
    set.shredShot = upload_rows(SHRED_SHOT_ROWS, 10, 10);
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
    set.embossPressWidth = 88; set.embossPressHeight = 42;
    set.hydraManifoldWidth = 106; set.hydraManifoldHeight = 16;
    set.hydraTankWidth = 36; set.hydraTankHeight = 36;
    set.hydraTankOpenWidth = 36; set.hydraTankOpenHeight = 36;
    set.hydraPodWidth = 30; set.hydraPodHeight = 30;
    set.shredRailWidth = 16; set.shredRailHeight = 9;
    set.shredTrolleyWidth = 48; set.shredTrolleyHeight = 10;
    set.shredCarriageWidth = 70; set.shredCarriageHeight = 38;
    set.shredCoreWidth = 34; set.shredCoreHeight = 28;
    set.shredCoreOpenWidth = 34; set.shredCoreOpenHeight = 28;
    set.shredBladeWidth = 54; set.shredBladeHeight = 54;
    set.shredShotWidth = 10; set.shredShotHeight = 10;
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
