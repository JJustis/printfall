#include "enemy_sprites.h"
#include "enemy.h"

#include <cstring>
#include <vector>

// 24x24 pixel-art foes from the same cyborg-printer reality as the boss:
// riveted steel plating, copper ink tanks/pipes, orange hazard accents, and
// glowing cyan ink. Drawn at 2x (48px) with nearest-neighbor filtering.
static const Pixel COL_NONE     = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE  = { 16, 14, 24, 255 };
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
static const Pixel COL_SUIT_D   = { 160, 48, 34, 255 };
static const Pixel COL_RED      = { 226, 84, 42, 255 };
static const Pixel COL_INK      = { 80, 220, 240, 255 };
static const Pixel COL_INK_BR   = { 190, 250, 255, 255 };
static const Pixel COL_INK_DEEP = { 24, 60, 80, 255 };
static const Pixel COL_EYE      = { 255, 70, 60, 255 };
static const Pixel COL_EYE_HOT  = { 255, 190, 170, 255 };
static const Pixel COL_GREEN    = { 60, 160, 90, 255 };
static const Pixel COL_VISOR_G  = { 140, 245, 160, 255 };
static const Pixel COL_BLACK    = { 10, 10, 18, 255 };
static const Pixel COL_SKIN     = { 238, 190, 150, 255 };
static const Pixel COL_SKIN_D   = { 186, 130, 98, 255 };
static const Pixel COL_SKIN_L   = { 255, 220, 190, 255 };

// clang-format off
static const char* WALKER_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "....oHLo................",
    "...oooooo...............",
    "...oHHLLo...............",
    "...oLHLPo...............",
    "...oDPPPo...............",
    "...oCCcbo...............",
    "...obooooooooooooooo....",
    "...oDolhhhPPPPPPPloooo..",
    ".....omhmmmmmmmmhmhllo..",
    ".....ohlllllhllllhdeEo..",
    ".....oomdddmdddmmOdeeo..",
    ".....ooOmOmOmOmOmmmmmo..",
    ".....oomYmYmYmYmYmooDLo.",
    "....omOomOmmooooOmmoDDc.",
    "....ooooooooooOmmoooobc.",
    "...oYoo......oooooYoo...",
    "...ohmoYoo..oYoo.ohmo...",
    ".oloooohmo..ohmo.ooolo..",
    ".omo.olooo.olooo...omo..",
    ".omo.omo...omo.....omo..",
    "Ohodmomo...omo....ohodmO",
    "ooooOhodmoohodmO..oooooo",
    "....oooooooooooo........",
};

static const char* FLYER_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    "........................",
    "........................",
    ".......oooooooooo.......",
    ".......ohhhLLLLmo.......",
    ".......olllPPPPmo.......",
    ".ohlllmodddddddmomlllho.",
    "oPLmhmmodoCccbomommhmLP.",
    ".PoooooodobwCcoOooooooP.",
    "...oLo.odobCccoeo.oLo...",
    "...oOo.odobccbooo.oOo...",
    "...ocooodoooooohoooco...",
    ".....oHohddddddmoHo.....",
    ".....oPomodlldomoPo.....",
    ".....ocomoddddomoco.....",
    ".....ooomoooooomooo.....",
    ".......ooooLDoooo.......",
    "..........oooo..........",
    "...........Oc...........",
    "...........cc...........",
    "...........C............",
    "............c...........",
    "...........b............",
};

static const char* TURRET_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "..........ohhlllo.......",
    "..........odeEedo.......",
    "..........odeeedo.......",
    "........ooodddddooo.....",
    "...oLHDoolooooooolo.....",
    "...oooooohlllmmolhhPPPo.",
    "...oHHLoollllllomhmmmYb.",
    "...oDPLoohhmmdmodddddOcb",
    "...oPPcoDmhmmdmOmmmmmOCb",
    "...oYORDPmmmmdmodddddRo.",
    "...oOYOboddddddoooooooo.",
    "...oOOOoooooooooooo.....",
    "...ooooo........omo.....",
    ".....odo........odo.....",
    "..olhooolllllmmmooommo..",
    "..ommmmmmmmmmmmmmmmmmo..",
    "..odOYOYOYOYOYOYOYOYdo..",
    "..oooooooooooooooooooo..",
    "........................",
};
// clang-format on

// Void Trooper (hostile) and Void Settler (friendly): humans in space combat
// suits with jetpacks, in the same power-armor style as the protagonist.
// Frames 0-3 are the run cycle, frame 4 is the idle/wave pose.
static const char* HUMANOID_TROOPER_FRAMES[5][ENEMY_SPRITE_SIZE] = {
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........lwwhkll.........",
    "........lllkkem.........",
    "........llkeewo.........",
    "...oHo..llkeeko.........",
    "..oHoLo.ooooooo.........",
    "..oHoLohoooooooo........",
    "..oHoLolowwhlllo....e...",
    "..owoPololweemmo...lo...",
    "..oDoPololewoohwwhhhhooo",
    "..oPoDooddllhllllmOwlhlo",
    "..olomoooddewolhlllllkhk",
    "...YOOllolmomdddddddddoo",
    "...odomoolhhhloooooooooo",
    "....owhhomoowowhho......",
    "....ohwlo....ohwlo......",
    "....omlmo....omlmo......",
    ".omlooooo....oooomlo....",
    "ohhlmmo........olhlmho..",
    "ollmmdo........omlmmlo..",
    "oodmdoo........oodmdoo..",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........lwwhkll.........",
    "........lllkkem.........",
    "........llkeewo.........",
    "...oHo..llkeeko.........",
    "..oHoLo.ooooooo.........",
    "..oHoLohoooooooo........",
    "..oHoLolowwhlllo....e...",
    "..owoPololweemmo...lo...",
    "..oDoPololewoohwwhhhhooo",
    "..oPoDooddllhllllmOwlhlo",
    "..olomoooddewolhlllllkhk",
    "...YOOllolmomdddddddddoo",
    "...odomoolhhhloooooooooo",
    ".......owmoowmo.........",
    "......owhhoowhho........",
    "......ohwloohwlo........",
    "......omlmoomlmo........",
    "....ohhlmmooolhlmho.....",
    "....ollmmdo.omlmmlo.....",
    "....oodmdoo.oodmdoo.....",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........lwwhkll.........",
    "........lllkkem.........",
    "........llkeewo.........",
    "...oHo..llkeeko.........",
    "..oHoLo.ooooooo.........",
    "..oHoLohoooooooo........",
    "..oHoLolowwhlllo....e...",
    "..owoPololweemmo...lo...",
    "..oDoPololewoohwwhhhhooo",
    "..oPoDooddllhllllmOwlhlo",
    "..olomoooddewolhlllllkhk",
    "...YOOllolmomowhhoddddoo",
    "...odomoolhhhohwlooooooo",
    "...owhhowmoowomlmo......",
    "...ohwlo.....oooolhlmho.",
    "...omlmo........omlmmlo.",
    "..omlooo........oodmdoo.",
    ".ohhlmmo................",
    ".ollmmdo................",
    ".oodmdoo................",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........lwwhkll.........",
    "........lllkkem.........",
    "........llkeewo.........",
    "...oHo..llkeeko.........",
    "..oHoLo.ooooooo.........",
    "..oHoLohoooooooo........",
    "..oHoLolowwhlllo....e...",
    "..owoPololweemmo...lo...",
    "..oDoPololewoohwwhhhhooo",
    "..oPoDooddllhllllmOwlhlo",
    "..olomoooddewolhlllllkhk",
    "...YOOllolmomdddddddddoo",
    "...odomoolhhhloooooooooo",
    ".......owmoowmo.........",
    ".......owhhowhho........",
    ".......ohwlohwlo........",
    ".......omlmomlmo........",
    "......ohhlmooolhlmho....",
    "......ollmmdoomlmmlo....",
    "......oodmdoooodmdoo....",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........lwwhkll.........",
    "........lllkkem.........",
    "........llkeewo.........",
    "...oHo..llkeeko.........",
    "..oHoLo.ooooooo.........",
    "..oHoLohoooooooo........",
    "..oHoLolowwhlllo....e...",
    "..owoPololweemmo...lo...",
    "..oDoPololewoohwwhhhhooo",
    "..oPoDooddllhllllmOwlhlo",
    "..olomoooddewolhlllllkhk",
    "...YOOllolmomdddddddddoo",
    "...odomoolhhhloooooooooo",
    ".....owhhoooowhho.......",
    ".....ohwlo..ohwlo.......",
    ".....omlmo..omlmo.......",
    "...omloooo..oooomlo.....",
    "..ohhlmmo.....olhlmho...",
    "..ollmmdo.....omlmmlo...",
    "..oodmdoo.....oodmdoo...",
    "........................",
    },
};

static const char* HUMANOID_SETTLER_FRAMES[5][ENEMY_SPRITE_SIZE] = {
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........RYYOkRR.........",
    "........RRRkkGr.........",
    "........RRkGGYo.........",
    "...oHo..RRgGGgo.........",
    "..oHoLo.ooooooo.........",
    "..oHoLoOoooooooo........",
    "..oHoLoRoYYORRRo........",
    "..owoPoRoRYYYrro........",
    "..oDoPoRoRYwoolOYo......",
    "..oPoDooddRRORm.oOoOo...",
    "..olomoooddYYom..oYoOoo.",
    "...YOORRoRrordd....orol.",
    "...odorooROOORo.........",
    "....oYOOorooYoYOOo......",
    "....oOwRo....oOwRo......",
    "....orRro....orRro......",
    ".orRooooo....oooorRo....",
    "oOORrro........oRORrOo..",
    "oRRrrdo........orRrrRo..",
    "oodmdoo........oodmdoo..",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........RYYOkRR.........",
    "........RRRkkGr.........",
    "........RRkGGYo.........",
    "...oHo..RRgGGgo.........",
    "..oHoLo.ooooooo.........",
    "..oHoLoOoooooooo........",
    "..oHoLoRoYYORRRo........",
    "..owoPoRoRYYYrro........",
    "..oDoPoRoRYwoolOYo......",
    "..oPoDooddRRORm.oOoOo...",
    "..olomoooddYYom..oYoOoo.",
    "...YOORRoRrordd....orol.",
    "...odorooROOORo.........",
    ".......oYrooYro.........",
    "......oYOOooYOOo........",
    "......oOwRooOwRo........",
    "......orRroorRro........",
    "....oOORrroooRORrOo.....",
    "....oRRrrdo.orRrrRo.....",
    "....oodmdoo.oodmdoo.....",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........RYYOkRR.........",
    "........RRRkkGr.........",
    "........RRkGGYo.........",
    "...oHo..RRgGGgo.........",
    "..oHoLo.ooooooo.........",
    "..oHoLoOoooooooo........",
    "..oHoLoRoYYORRRo........",
    "..owoPoRoRYYYrro........",
    "..oDoPoRoRYwoolOYo......",
    "..oPoDooddRRORm.oOoOo...",
    "..olomoooddYYom..oYoOoo.",
    "...YOORRoRroroY....orol.",
    "...odorooROOOoO.........",
    "...oYOOoYrooYorRro......",
    "...oOwRo.....ooooRORrOo.",
    "...orRro........orRrrRo.",
    "..orRooo........oodmdoo.",
    ".oOORrro................",
    ".oRRrrdo................",
    ".oodmdoo................",
    "........................",
    },
    {
    "........................",
    "........................",
    "........ooooooo.........",
    "........RYYOkRR.........",
    "........RRRkkGr.........",
    "........RRkGGYo.........",
    "...oHo..RRgGGgo.........",
    "..oHoLo.ooooooo.........",
    "..oHoLoOoooooooo........",
    "..oHoLoRoYYORRRo........",
    "..owoPoRoRYYYrro........",
    "..oDoPoRoRYwoolOYo......",
    "..oPoDooddRRORm.oOoOo...",
    "..olomoooddYYom..oYoOoo.",
    "...YOORRoRrordd....orol.",
    "...odorooROOORo.........",
    ".......oYrooYro.........",
    ".......oYOOoYOOo........",
    ".......oOwRoOwRo........",
    ".......orRrorRro........",
    "......oOORroooRORrOo....",
    "......oRRrrdoorRrrRo....",
    "......oodmdoooodmdoo....",
    "........................",
    },
    {
    "...................ooo..",
    "...................wYYo.",
    "........ooooooo....OYYo.",
    "........RYYOkRR....Orro.",
    "........RRRkkGr....YO...",
    "........RRkGGYo...oo....",
    "...oHo..RRgGGgo...Or....",
    "..oHoLo.ooooooo..oOr....",
    "..oHoLoOooooooo.oOOY....",
    "..oHoLoRoYYORRR.rOo.....",
    "..owoPoRoRYYYrr.........",
    "..oDoPoRoRYwool.........",
    "..oPoDooddRRORm.........",
    "..olomoooddYYom.........",
    "...YOORRoRrordd.........",
    "...odorooROOORo.........",
    ".....oYOOooooYOOo.......",
    ".....oOwRo..oOwRo.......",
    ".....orRro..orRro.......",
    "...orRoooo..oooorRo.....",
    "..oOORrro.....oRORrOo...",
    "..oRRrrdo.....orRrrRo...",
    "..oodmdoo.....oodmdoo...",
    "........................",
    },
};

static const char* const CENTIPEDE_HEAD_ROWS[ENEMY_SPRITE_SIZE] = {
    "...oY..o................",
    "....om.Ym...............",
    ".....om..l..............",
    ".......l..o.............",
    "........o...............",
    ".........ooooo..........",
    ".......oommmmmoo.......Y",
    ".....oomhhhhlllmoo...om.",
    ".....PHHHHLLLLLPloooo.o.",
    "....oDPPPPPPPPPDlmolmo..",
    "....omhllldmmmmmmdoo....",
    "...oCollllddoeEdddollo..",
    "...oCoOmOlOdoeroeEooobc.",
    "...obomYmYdYdddoeroooo..",
    "....ommmmmdddddooooo....",
    "....ommmmmmmCmmmmmolmo..",
    ".....ommmmmmmmmmmoooo.o.",
    ".....oommmmmmmmmoo...om.",
    ".......mhmmmhmoo.......Y",
    "........dddddo..........",
    "........................",
    "........................",
    "........................",
    "........................",
};

static const char* const CENTIPEDE_BODY_ROWS[ENEMY_SPRITE_SIZE] = {
    "....o..............o....",
    "...Yo..............oY...",
    ".....ol..........lo.....",
    "........................",
    ".......oo.......o.......",
    ".......o...ooo.o........",
    "........ooommmooo.......",
    ".......omhhhhlllmo......",
    "......olhhhhhhllllo.....",
    ".....ohlhhhhhhlllhlo....",
    ".....olllllllllllllo....",
    "....oPLHHHHHLLLLLLPmo...",
    "....oPOYPPOYPPOYPPPmo...",
    "....oDDDDDDDDDDDDDDmo...",
    ".....omdddoCccodddmo....",
    ".....ohdddocCcoddhdo....",
    "......odddobbbodddo.....",
    ".......odddddddddo......",
    "........ooommmooo.......",
    ".......o...ooo.o........",
    "......o.m.......o.......",
    ".....o.m.......m.o......",
    "...Yo.............oY....",
    "........................",
};

static const char* const CENTIPEDE_TAIL_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    ".......Y................",
    "........o...............",
    ".........om.............",
    ".........lo.............",
    ".............ooo........",
    "..........ooommmooo.....",
    ".........oohhhhhlloo....",
    "........oolhhhhhllloo...",
    "....ooooomhlhhhllllho...",
    ".bcCollloLHHHHLLLLLPoo..",
    "bcCcbhmmoPPPPPPPPPPPmo..",
    ".bcbommmoDDDDDDDDDDDoo..",
    "....ooooomhdddddocoho...",
    "........ooddddddoCooo...",
    ".........oodddddocoo....",
    "..........ooodddooo.....",
    "...........o.ooo........",
    ".........mo....o........",
    ".........od.....o.......",
    ".......Yo........oY.....",
    ".......Y................",
    "........................",
};

// Higher-level foes: heavy ram, hovering dive-bomber and shielded orb cannon.
// clang-format off
static const char* CHARGER_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    ".....oooooooooo.........",
    "....ohhllllllmmo........",
    "...ohllmmmmmmmmmo.......",
    "...olmoPPPPPPomdo.......",
    "...oldomoLHLHmodo.......",
    "...oldommmmmmmodo.......",
    "...ohdmoOYYYYOmodo......",
    "...ohdmoYeeeYmoddo......",
    "...olldmoOYYOmoddlo.....",
    "...olllmmmmmmmddllo.....",
    "..ooDhhllllllllldoo.....",
    "..oDDmmmmmmmmmmmddo.....",
    "..oDDmoooommmmoooodo....",
    "..oDDmoDdommdoDooodoo...",
    "..oDDmoDdommdoDoHHLLo...",
    "..oDDmoDdommdoDohLLmmo..",
    "..oDDmoDdommdoDoommmmo..",
    "..ooDoooooDoooooohLLLo..",
    "..oYomoYYomoYYoYommmmo..",
    "..oooooooooooooooooooo..",
    "..ohdmodmodmodmodmoddo..",
    "..oooooooooooooooooooo..",
};

static const char* BOMBER_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    "........................",
    "....ooo..........ooo....",
    "...ohllo........ollho...",
    "...ommlo........olmmo...",
    "..ooomlooooooooooomloo..",
    ".ohllllmmmmmmmmmmllllho.",
    "oPLmmhhllllllllllhhmmLPo",
    "oPPoooommmmmmmmmmoooooPo",
    ".oo.oommddddddddmmoo.oo.",
    "....oomdommooommdmoo....",
    "....oomdomYccYmdomo.....",
    "....oomdomccCbmdmoo.....",
    "....oomdoommmmodmo......",
    ".....ooooodddddooo......",
    ".......oodddddoo........",
    ".......ooYoooYoo........",
    "........oOo.oOo.........",
    "........oYo.oYo.........",
    ".........o...o..........",
    "........................",
    "........................",
    "........................",
};

static const char* WARDEN_ROWS[ENEMY_SPRITE_SIZE] = {
    "........................",
    "........................",
    ".......oooooooooo.......",
    ".....oohhllllllhhoo.....",
    "....ohllmmmmmmmmllho....",
    "...ohlmPPYYYYYYPPmlho...",
    "..ohlmPYYooooooYYPmlho..",
    "..ohmmPYooHHHHooYPmmho..",
    "..omlmPooHllllHooPmlmo..",
    "..omlmPooHleeeHooPmlmo..",
    "..omlmPooHleeEHooPmlmo..",
    "..omlmPooHleeeHooPmlmo..",
    "..omlmPooHllllHooPmlmo..",
    "..ohmmPYooHHHHooYPmmho..",
    "..ohlmPYYooooooYYPmlho..",
    "...ohlmPPYYYYYYPPmlho...",
    "....ohllmmmmmmmmllho....",
    ".....oohhllllllhhoo.....",
    ".......oooooooooo.......",
    "......om.o....o.mo......",
    ".....ommo......ommo.....",
    ".....oOo........oOo.....",
    "......o..........o......",
    "........................",
};

// clang-format on

static Pixel char_to_color(char c) {
    switch (c) {
        case 'o': return COL_OUTLINE;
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
        case 'r': return COL_SUIT_D;
        case 'c': return COL_INK;
        case 'C': return COL_INK_BR;
        case 'b': return COL_INK_DEEP;
        case 'e': return COL_EYE;
        case 'E': return COL_EYE_HOT;
        case 'g': return COL_GREEN;
        case 'k': return COL_BLACK;
        case 's': return COL_SKIN;
        case 'S': return COL_SKIN_D;
        case 't': return COL_SKIN_L;
        case 'G': return COL_VISOR_G;
        default:  return COL_NONE;
    }
}

static const char* const* rows_for_type(EnemyType type) {
    switch (type) {
        case EnemyType::Walker: return WALKER_ROWS;
        case EnemyType::Flyer:  return FLYER_ROWS;
        case EnemyType::Turret: return TURRET_ROWS;
        case EnemyType::Centipede: return CENTIPEDE_HEAD_ROWS;
        case EnemyType::Humanoid: return HUMANOID_TROOPER_FRAMES[0];
        case EnemyType::Charger: return CHARGER_ROWS;
        case EnemyType::Bomber:  return BOMBER_ROWS;
        case EnemyType::Warden:  return WARDEN_ROWS;
    }
    return WALKER_ROWS;
}

SpriteTexture enemy_sprite_create(EnemyType type) {
    const char* const* rows = rows_for_type(type);

    static std::vector<Pixel> pixels(ENEMY_SPRITE_SIZE * ENEMY_SPRITE_SIZE);
    for (int row = 0; row < ENEMY_SPRITE_SIZE; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < ENEMY_SPRITE_SIZE; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * ENEMY_SPRITE_SIZE + col] = char_to_color(c);
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = ENEMY_SPRITE_SIZE;
    frame.height = ENEMY_SPRITE_SIZE;
    return sprite_upload(frame);
}

SpriteTexture enemy_sprite_create_centipede_part(int part) {
    const char* const* rows = CENTIPEDE_BODY_ROWS;
    if (part == 0) rows = CENTIPEDE_HEAD_ROWS;
    else if (part == 1) rows = CENTIPEDE_BODY_ROWS;
    else rows = CENTIPEDE_TAIL_ROWS;

    static std::vector<Pixel> pixels(ENEMY_SPRITE_SIZE * ENEMY_SPRITE_SIZE);
    for (int row = 0; row < ENEMY_SPRITE_SIZE; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < ENEMY_SPRITE_SIZE; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * ENEMY_SPRITE_SIZE + col] = char_to_color(c);
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = ENEMY_SPRITE_SIZE;
    frame.height = ENEMY_SPRITE_SIZE;
    return sprite_upload(frame);
}

HumanoidSprites enemy_sprites_create_humanoid(bool friendly) {
    const char* const (*rows)[ENEMY_SPRITE_SIZE] =
        friendly ? HUMANOID_SETTLER_FRAMES : HUMANOID_TROOPER_FRAMES;

    HumanoidSprites sprites = {};
    for (int f = 0; f < 5; f++) {
        static std::vector<Pixel> pixels(ENEMY_SPRITE_SIZE * ENEMY_SPRITE_SIZE);
        for (int row = 0; row < ENEMY_SPRITE_SIZE; row++) {
            const char* line = rows[f][row];
            int lineLen = (int)strlen(line);
            for (int col = 0; col < ENEMY_SPRITE_SIZE; col++) {
                char c = (col < lineLen) ? line[col] : '.';
                pixels[row * ENEMY_SPRITE_SIZE + col] = char_to_color(c);
            }
        }
        SpriteFrame frame;
        frame.pixels = pixels.data();
        frame.width = ENEMY_SPRITE_SIZE;
        frame.height = ENEMY_SPRITE_SIZE;
        sprites.frames[f] = sprite_upload(frame);
    }
    return sprites;
}

HumanoidSprites enemy_sprites_create_cyborg() {
    HumanoidSprites sprites = {};
    static std::vector<Pixel> pixels[5];
    for (int f = 0; f < 5; f++) {
        pixels[f].assign(ENEMY_SPRITE_SIZE * ENEMY_SPRITE_SIZE, COL_NONE);
        for (int row = 0; row < ENEMY_SPRITE_SIZE; row++) {
            const char* line = HUMANOID_TROOPER_FRAMES[f][row];
            int lineLen = (int)strlen(line);
            for (int col = 0; col < ENEMY_SPRITE_SIZE; col++) {
                char c = (col < lineLen) ? line[col] : '.';
                char out = c;
                switch (c) {
                    case 'l': out = 'm'; break;
                    case 'm': out = 'd'; break;
                    case 'h': out = 'l'; break;
                    case 'w': out = 'h'; break;
                    case 'e': out = 'G'; break;
                    case 'O': out = 'G'; break;
                    case 'Y': out = 'g'; break;
                    case 'P': out = 'g'; break;
                    case 'R': out = 'G'; break;
                    default:  break;
                }
                pixels[f][row * ENEMY_SPRITE_SIZE + col] = char_to_color(out);
            }
        }
        SpriteFrame frame;
        frame.pixels = pixels[f].data();
        frame.width = ENEMY_SPRITE_SIZE;
        frame.height = ENEMY_SPRITE_SIZE;
        sprites.frames[f] = sprite_upload(frame);
    }
    return sprites;
}
