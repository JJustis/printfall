#include "player_sprites.h"

#include <cstring>
#include <vector>

// 24x24 pixel-art armored bounty-hunter style character (drawn at 2x = 48px):
// orange power-suit with big rounded shoulder pauldron, green visor helmet,
// chunky highlighted knee guards, an arm cannon ("blaster") on the front arm,
// and a plasma whip-sword rendered procedurally from the back hand (so it can animate).
static const int SPRITE_W = 24;
static const int SPRITE_H = 24;

static const Pixel COL_NONE     = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE  = { 16, 14, 24, 255 };
static const Pixel COL_SUIT     = { 226, 84, 42, 255 };    // orange power suit
static const Pixel COL_SUIT_D   = { 160, 48, 34, 255 };    // deep red-orange shading
static const Pixel COL_SUIT_L   = { 255, 150, 60, 255 };   // bright orange highlight
static const Pixel COL_SUIT_HI  = { 255, 186, 120, 255 };  // hot edge highlight
static const Pixel COL_GOLD     = { 250, 210, 90, 255 };   // chest core / whip hilt gold
static const Pixel COL_VISOR    = { 140, 245, 160, 255 };  // green visor
static const Pixel COL_VISOR_D  = { 30, 90, 70, 255 };
static const Pixel COL_VISOR_F  = { 18, 26, 30, 255 };
static const Pixel COL_UNDER    = { 52, 56, 80, 255 };     // dark under-suit
static const Pixel COL_UNDER_L  = { 84, 92, 120, 255 };
static const Pixel COL_METAL    = { 110, 120, 144, 255 };  // arm cannon metal
static const Pixel COL_METAL_D  = { 62, 70, 92, 255 };
static const Pixel COL_METAL_L  = { 176, 188, 212, 255 };
static const Pixel COL_BORE     = { 14, 16, 24, 255 };
static const Pixel COL_CYAN     = { 90, 220, 240, 255 };   // cannon muzzle glow
static const Pixel COL_WHIP     = { 240, 80, 210, 255 };   // plasma whip sword
static const Pixel COL_WHIP_L   = { 255, 160, 240, 255 };
static const Pixel COL_WHITE    = { 255, 235, 255, 255 };

// clang-format off

static const char* IDLE0[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    ".....ohYYoooohYYo.......",
    ".....oYwOo..oYwOo.......",
    ".....oRORo..oRORo.......",
    "...oROoooo..ooooROo.....",
    "..oYYORRo.....oOYORYo...",
    "..oOORRmo.....oRORROo...",
    "..oomdmoo.....oomdmoo...",
    "........................",
};

static const char* IDLE1[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    ".......ohRoohohYYo......",
    ".....ohYYoo..oYwOo......",
    ".....oYwOo...oRORo......",
    ".....oRORo...oooROo.....",
    "..oYYORRoo....oOYORYo...",
    "..oOORRmo.....oRORROo...",
    "..oomdmoo.....oomdmoo...",
    "........................",
};

static const char* RUN0[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    "....ohYYoRoohohYYo......",
    "....oYwOo....oYwOo......",
    "....oRORo....oRORo......",
    ".oROooooo....ooooROo....",
    "oYYORRo........oOYORYo..",
    "oOORRmo........oRORROo..",
    "oomdmoo........oomdmoo..",
    "........................",
};

static const char* RUN1[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    ".......ohRoohRo.........",
    "......ohYYoohYYo........",
    "......oYwOooYwOo........",
    "......oRORooRORo........",
    "....oYYORRoooOYORYo.....",
    "....oOORRmo.oRORROo.....",
    "....oomdmoo.oomdmoo.....",
    "........................",
};

static const char* RUN2[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRohYYommmdmo",
    "...oDoRooOYYYoYwOooooooo",
    "...ohYYohRoohoRORo......",
    "...oYwOo.....ooooOYORYo.",
    "...oRORo........oRORROo.",
    "..oROooo........oomdmoo.",
    ".oYYORRo................",
    ".oOORRmo................",
    ".oomdmoo................",
    "........................",
};

static const char* RUN3[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    ".......ohRoohRo.........",
    ".......ohYYohYYo........",
    ".......oYwOoYwOo........",
    ".......oRORoRORo........",
    "......oYYORoooOYORYo....",
    "......oOORRmooRORROo....",
    "......oomdmoooomdmoo....",
    "........................",
};

static const char* JUMP[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyooLhhLLLLooo",
    "....ROOOoOywYOMMMddMMLoo",
    "....oDDoDDOOhoMLMMMMMbco",
    ".....DDooDDyRmmmmmmmmdmo",
    "...yoYOOoORoohYYoooooooo",
    "...ohYYohRoooYwOo.......",
    "...oYwOooDoDoRORo.......",
    "...oRORo....oooOYORYo...",
    "...ooYYORRo...oRORROo...",
    "....oOORRmo...oomdmoo...",
    "....oomdmoo.............",
    "........................",
    "........................",
    "........................",
};

static const char* FALL[24] = {
    "........................",
    "........................",
    "........ooooooo.........",
    "........OhhYvOO.........",
    "........OOOvvGR.........",
    "........OOvGGho.........",
    "........OOgGGgo.........",
    "........ooooooo.........",
    "....oYYYoooooooo........",
    "....YhOOohhYOOOo........",
    "...oOOOOoOhyyRRo........",
    "....ROOOoOywooLhhLLLLooo",
    "....oDDoDDOOYOMMMddMMLoo",
    ".....DDooDDyhoMLMMMMMbco",
    "...yoYOOoORoRmmmmmmmmdmo",
    "...oDoRooOYYYOoooooooooo",
    "....ohYYoRoohohYYo......",
    "....oYwOo....oYwOo......",
    "....oRORo....oRORo......",
    "..oYYORRo....ooOYORYo...",
    "..oOORRmo.....oRORROo...",
    "..oomdmoo.....oomdmoo...",
    "........................",
    "........................",
};

// Airborne tuck: the character curled up (helmet, folded boots, knee guard,
// hugged arm cannon and coiled whip) for the front-flip animation.
static const char* TUCK_ROWS[SPRITE_H] = {
    "..........ooooooo.......",
    "..........OhhYvOO.......",
    "..........OOOvvGRo......",
    "..........OOvGGhoo......",
    ".......oooOOgGGgoo......",
    "......owhYoooooooo......",
    "..wP.owYYYYOOOOoo.......",
    ".P..owYYYOOOOOORo.......",
    "....PpOYOOOOOORRR.......",
    "P..oYYYOOhyyRRRRRo......",
    "...oYOOOOywyRRRRRo......",
    "w..oOOOOOyyORRRRRo......",
    "...oOORRRRRodDRooYoooooo",
    "P...ODdRRRRDDDoYoOhhLLbc",
    "....oDdRRRoYhYYOoOLMMMcb",
    ".P...oDdRRoYwYORoRmmmdmb",
    "...ooooooRoRROoooooooooo",
    "..oYYYORRoDoYYoo........",
    "..oYwOoooo.oRRO.........",
    "..oROoYYORo.............",
    "...omoYwORo.............",
    ".....oRORmoP............",
    "......omdmo.............",
    "........................",
};
// clang-format on

static Pixel char_to_color(char c) {
    switch (c) {
        case 'o': return COL_OUTLINE;
        case 'O': return COL_SUIT;
        case 'R': return COL_SUIT_D;
        case 'Y': return COL_SUIT_L;
        case 'h': return COL_SUIT_HI;
        case 'y': return COL_GOLD;
        case 'G': return COL_VISOR;
        case 'g': return COL_VISOR_D;
        case 'v': return COL_VISOR_F;
        case 'D': return COL_UNDER;
        case 'd': return COL_UNDER_L;
        case 'M': return COL_METAL;
        case 'm': return COL_METAL_D;
        case 'L': return COL_METAL_L;
        case 'b': return COL_BORE;
        case 'c': return COL_CYAN;
        case 'P': return COL_WHIP;
        case 'p': return COL_WHIP_L;
        case 'w': return COL_WHITE;
        default:  return COL_NONE;
    }
}

static SpriteTexture build_frame(const char* const rows[SPRITE_H]) {
    static std::vector<std::vector<Pixel>> keepAlive; // pixel buffers must outlive upload call
    std::vector<Pixel> pixels(SPRITE_W * SPRITE_H);

    for (int row = 0; row < SPRITE_H; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < SPRITE_W; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * SPRITE_W + col] = char_to_color(c);
        }
    }

    keepAlive.push_back(std::move(pixels));

    SpriteFrame frame;
    frame.pixels = keepAlive.back().data();
    frame.width = SPRITE_W;
    frame.height = SPRITE_H;

    return sprite_upload(frame);
}

PlayerSpriteSet player_sprites_load() {
    PlayerSpriteSet set;
    set.spriteWidth = SPRITE_W;
    set.spriteHeight = SPRITE_H;

    set.idle[0] = build_frame(IDLE0);
    set.idle[1] = build_frame(IDLE1);
    set.idleFrameCount = 2;

    set.run[0] = build_frame(RUN0);
    set.run[1] = build_frame(RUN1);
    set.run[2] = build_frame(RUN2);
    set.run[3] = build_frame(RUN3);
    set.runFrameCount = 4;

    set.jump[0] = build_frame(JUMP);
    set.fall[0] = build_frame(FALL);
    set.tuck = build_frame(TUCK_ROWS);

    return set;
}

const SpriteTexture& player_sprites_get_frame(const PlayerSpriteSet& set, PlayerAnim anim, float animTime) {
    const float idleFrameDuration = 0.5f;
    const float runFrameDuration = 0.1f;

    switch (anim) {
        case PlayerAnim::Idle: {
            int frame = (int)(animTime / idleFrameDuration) % set.idleFrameCount;
            return set.idle[frame];
        }
        case PlayerAnim::Run: {
            int frame = (int)(animTime / runFrameDuration) % set.runFrameCount;
            return set.run[frame];
        }
        case PlayerAnim::Jump:
            return set.jump[0];
        case PlayerAnim::Fall:
            return set.fall[0];
    }

    return set.idle[0];
}
