#include "dropship_sprites.h"

#include <cstring>
#include <vector>

static const Pixel COL_NONE     = { 0, 0, 0, 0 };
static const Pixel COL_OUTLINE  = { 16, 14, 24, 255 };
static const Pixel COL_BLACK    = { 10, 10, 18, 255 };
static const Pixel COL_METAL_D  = { 54, 60, 78, 255 };
static const Pixel COL_METAL_M  = { 88, 96, 120, 255 };
static const Pixel COL_METAL_L  = { 132, 142, 170, 255 };
static const Pixel COL_SHEEN    = { 244, 248, 255, 255 };
static const Pixel COL_VIOLET_1 = { 30, 26, 58, 255 };
static const Pixel COL_VIOLET_2 = { 56, 48, 104, 255 };
static const Pixel COL_VIOLET_3 = { 92, 80, 158, 255 };
static const Pixel COL_VIOLET_4 = { 140, 126, 214, 255 };
static const Pixel COL_VIOLET_5 = { 196, 186, 246, 255 };
static const Pixel COL_GLASS_D  = { 16, 40, 66, 255 };
static const Pixel COL_GLASS_M  = { 42, 126, 160, 255 };
static const Pixel COL_GLASS_L  = { 170, 244, 255, 255 };
static const Pixel COL_CYAN_E   = { 80, 220, 240, 255 };
static const Pixel COL_CYAN_BR  = { 206, 250, 255, 255 };
static const Pixel COL_CYAN_D   = { 40, 120, 160, 255 };
static const Pixel COL_RED_E    = { 255, 110, 50, 255 };
static const Pixel COL_GOLD_BR  = { 255, 216, 120, 255 };
static const Pixel COL_RED_D    = { 170, 52, 36, 255 };

static const int SHIP_SPRITE_W = 36;
static const int SHIP_SPRITE_H = 24;

static Pixel ship_color(char c) {
    switch (c) {
        case 'o': return COL_OUTLINE;
        case 'k': return COL_BLACK;
        case 'd': return COL_METAL_D;
        case 'm': return COL_METAL_M;
        case 'l': return COL_METAL_L;
        case 'w': return COL_SHEEN;
        case '1': return COL_VIOLET_1;
        case '2': return COL_VIOLET_2;
        case '3': return COL_VIOLET_3;
        case '4': return COL_VIOLET_4;
        case '5': return COL_VIOLET_5;
        case '6': return COL_GLASS_D;
        case '7': return COL_GLASS_M;
        case '8': return COL_GLASS_L;
        case 'e': return COL_CYAN_E;
        case 'E': return COL_CYAN_BR;
        case 'f': return COL_CYAN_D;
        case 'R': return COL_RED_E;
        case 'Y': return COL_GOLD_BR;
        case 'r': return COL_RED_D;
        default:  return COL_NONE;
    }
}

// clang-format off
static const char* SHIP_FRIEND_ROWS[SHIP_SPRITE_H] = {
    "....................................",
    ".....ooooo................5.........",
    ".....o555oo...............l.........",
    "....oo5555oo....ooooooooo.m.........",
    "....o444555oooooowwwoooooolo........",
    "...oo4444444wwwwwwoo88888llooo......",
    "...o33333wwwwwwwwo888888888owooo....",
    "..oo33555wwwwwwwwo8ww7777k77owwoo...",
    "..o355555www55555o7w77776k66oww5oo..",
    "..o55555eee555555o7777776k6o55555oo.",
    "ooo555555555444454o666666ko5455555oo",
    "oeEf444444444444444444444o4444444E5o",
    "oEEf44444444444E4EEEeEEEeEE4eEEEe3E5",
    "oEEf333333333333e3333333333E333331oo",
    "oeEf223333333333333333333333EE221oo.",
    "oooo11222eEEeEEe3333EeEEeEEeff11oo..",
    "...ooo111fffffffEEeEffffffff11ooo...",
    "....o44oo1111111ffff11111111ooo.....",
    "....oo43333ooooo1111ooooooooo.......",
    ".....oo333oo...oooooo...............",
    "......o33oo.........................",
    "......oooo..........................",
    "....................................",
    "....................................",
};

static const char* SHIP_FOE_ROWS[SHIP_SPRITE_H] = {
    "....................................",
    ".....ooooo................5.........",
    ".....o555oo...............l.........",
    "....oo5555oo....ooooooooo.m.........",
    "....o444555oooooowwwoooooolo........",
    "...oo4444444wwwwwwoo88888llooo......",
    "...o33333wwwwwwwwo888888888owooo....",
    "..oo33555wwwwwwwwo8ww7777k77owwoo...",
    "..o355555www55555o7w77776k66oww5oo..",
    "..o55555RRR555555o7777776k6o55555oo.",
    "ooo555555555444454o666666ko5455555oo",
    "oRYr444444444444444444444o4444444Y5o",
    "oYYr44444444444Y4YYYRYYYRYY4RYYYR3Y5",
    "oYYr333333333333R3333333333Y333331oo",
    "oRYr223333333333333333333333YY221oo.",
    "oooo11222RYYRYYR3333YRYYRYYRrr11oo..",
    "...ooo111rrrrrrrYYRYrrrrrrrr11ooo...",
    "....o44oo1111111rrrr11111111ooo.....",
    "....oo43333ooooo1111ooooooooo.......",
    ".....oo333oo...oooooo...............",
    "......o33oo.........................",
    "......oooo..........................",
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
