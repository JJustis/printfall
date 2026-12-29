#include "tile.h"

#include <GL/gl.h>
#include <vector>

// One 16x32 source tile: an open two-layer scaffold with an X-braced truss
// on top, a riveted copper pipe clamped through the middle, and a second
// open truss layer underneath.  Transparent pixels let the background show
// through the open bracing.
static const int TILE_SIZE = 16;
static const int TILE_SOURCE_HEIGHT = 32;

static const char* TILE_ROWS[TILE_SOURCE_HEIGHT] = {
    "################",
    "llhhhlllllhhllll",
    "mmwmmmmmmmmmmwmm",
    "dddddddddddddddd",
    "#lm..........dl#",
    "#l.h........d.l#",
    "#l..m......d..l#",
    "#l...m....d...l#",
    "#l....h..d....l#",
    "#l.....md.....l#",
    "#l.....dm.....l#",
    "#l....d..h....l#",
    "#l...d....m...l#",
    "#l..d......m..l#",
    "################",
    "ddlddddooddddldd",
    "ooo#oo#ooooooooo",
    "####ll##########",
    "HHH#hh#LHHHHHLLH",
    "LLL#lh#hLLLLLLhL",
    "PPP#mm#PPPPPPPPP",
    "DDD#dd#DDDDDDDDD",
    "####dd##########",
    "#lm#mm#mmmmmmml#",
    "#lmm........dml#",
    "#l..ml....dm..l#",
    "#l....mmdm....l#",
    "#l....dmmm....l#",
    "#l..dm....ml..l#",
    "#ldm........mml#",
    "################",
    "ddlddddddddddldd",
};

struct TileColor { unsigned char r, g, b, a; };

static TileColor char_to_color(char c) {
    switch (c) {
        case '#': return { 18, 20, 28, 255 };
        case 'd': return { 54, 60, 78, 255 };
        case 'm': return { 88, 96, 120, 255 };
        case 'l': return { 132, 142, 170, 255 };
        case 'h': return { 186, 198, 224, 255 };
        case 'w': return { 238, 244, 255, 255 };
        case 'o': return { 28, 30, 42, 255 };
        case 'P': return { 150, 100, 62, 255 };
        case 'L': return { 196, 142, 86, 255 };
        case 'H': return { 242, 198, 132, 255 };
        case 'D': return { 104, 66, 42, 255 };
        case 'x': return { 14, 12, 16, 255 };
        case 'k': return { 52, 34, 34, 255 };
        case 'e': return { 255, 128, 44, 255 };
        case 'E': return { 255, 206, 104, 255 };
        case 'r': return { 180, 52, 34, 255 };
        case 'Y': return { 255, 214, 110, 255 };
        case 'O': return { 255, 122, 52, 255 };
        case 'R': return { 214, 54, 40, 255 };
        default:  return { 0, 0, 0, 0 };
    }
}

// Spiked hazard tile (16x24): four red-hot sawtooth teeth on top of a glowing
// red rail, a riveted steel plate, and the copper pipe band underneath.
static const int SPIKE_SOURCE_HEIGHT = 24;

static const char* SPIKE_ROWS[SPIKE_SOURCE_HEIGHT] = {
".wY..wY..wY..wY.",
    ".YO..YO..YO..YO.",
    "oORooORooORooORo",
    "oRROoRROoRROoRRO",
    "orrOorrOorrOorrO",
    "################",
    "OOOOOOOOOOOOOOOO",
    "RRRRRRRRRRRRRRRR",
    "rrrrrrrrrrrrrrrr",
    "dddddddddddddddd",
    "llhhllwllllhhlll",
    "mmmmwmmmmmmmwmmm",
    "ddlddddooddddldd",
    "ooo#oo#ooooooooo",
    "####ll##########",
    "HHH#hh#LHHHHHLLH",
    "LLL#lh#hLLLLLLhL",
    "PPP#mm#PPPPPPPPP",
    "DDD#dd#DDDDDDDDD",
    "####dd##########",
    "#lm#mm#mmmmmmml#",
    "#lmm........dml#",
    "#l..ml....dm..l#",
    "################",
};

// Breakable platform degradation frames (32x32, two 16px variants side by side):
// cracks, missing chunks and glowing embers as the platform crumbles.
static const int DEGRADE_WIDTH = 32;

static const char* DEGRADE_ROWS_0[TILE_SOURCE_HEIGHT] = {
    "###############################e",
    "llhh.lllllhhllllllhhhlllllhhllel",
    "mmwmmmmmmmmmmwmmmmwmmmmkmmmmmwmm",
    "ddeddedeEdddddddddddEddexkdddddd",
    "#lE..........el##lm..........el#",
    "#l.E........d.E##l.h........k.e#",
    "#l..m......d..k##e..E......d..x#",
    "#e...e....d...xk#e...m....x...lx",
    "#l....h..d....ex#l....e..d....l#",
    "#l.....md.....l##e.....EE.....l#",
    "#e.....de.....l##l.....Em.....E#",
    "#l....k..h....l##E....E..E....E#",
    "#l...d....m...e##l...e....m...l#",
    "#l..d......k..l##e..d......m..E#",
    "####.###kE#kx#####E#e##e#e###E##",
    "ddldeddooxdxdlddEdlddddookdddldd",
    "ooo#oo#ooxoooooo.o.#oo#oooxoooeo",
    "#e##ll####k.########ll####xE####",
    "HHH#hh#LHHxxHLLHHHH#hh#LHHE.HLLH",
    "LLLe.e#hLLLkLLhLLLL#lh#hLLLLxxhL",
    "..P#mm#PPPPPxPPPPPP#mmE.PPPPPkPP",
    "DDD#de#DDDDDDDDDDDD#dd#DDDDDxDEe",
    "##e#dd#########e####dd#######x..",
    "#lm#e.#emm.mmml#Elm#EE#mmmmmmm.#",
    "#lem........dmee.lme........de.x",
    "#l..mE....dm..e#el..el....dm..l.",
    "#e....mmdm......#l....eEdm....l#",
    "#e....demm.....##l....dEme....l#",
    "....dm....me..E##l..em....me..l#",
    "#edm........Eme##ldm........mml.",
    "..E###E.E#E########E######e###.#",
    "ddlddddddddddldddde.dddddddddld.",
};

static const char* DEGRADE_ROWS_1[TILE_SOURCE_HEIGHT] = {
    "###e#####################e######",
    "llh.hllE.lhhlllll.ehhlkxxlhhllll",
    "mmwkmmmmmmmE.emmmmwmmmmmmxxmmwmm",
    "ddddxedeeddE.dddddddddEdddekdedd",
    ".lm..........el##lm..........xl#",
    "el..........d.l##e.h........e.k#",
    "#l..e......e..l##l............xx",
    "#l...m....d...l##l........d...e#",
    "......h..x....l##.....e..e....l#",
    "#......Ed.....l##......md......#",
    "#l.....dm.....l##e.....E......l#",
    "#l....e..E....l##l....d........e",
    "e....d....m...k##....d....e.....",
    "e...e......e..xx#l..d......E...e",
    "##.##ee#..#.e#e.###E##..Eee###e#",
    "EdedeEdeod.ddededdlddddooddddldd",
    ".Eo#e.Eo.oeo..ooooo#oo#ooooe..oo",
    "e##el..#E####.######llE####e.###",
    "eH....#LHH..HLLHHHH#eE..HHHHELLH",
    "Le...e#hLL.eLL.LLLL#Ee..eLLLLLeE",
    "PPP#mm#...ePPPePPPPe....PePPPP..",
    "DDD#ddE..DDDDDDDDDDx..#EDDeDDDeD",
    ".###..#.#xkxx#..###E.x##E#.E####",
    "..E#....eeEexk..#lee..EE....Em.#",
    "............Ek.#el............e#",
    "....xl....de....#l..el....E...e#",
    ".........m....Ek#l......xx....x#",
    "..............e##l......Ex....k#",
    "el..d...........#l...m....mx....",
    "#.de........mm..#e.m........xm..",
    "..##......##..##..e###....e.....",
    "..ed......dd..d..dlded..Eed.....",
};

static const char* DEGRADE_ROWS_2[TILE_SOURCE_HEIGHT] = {
    "####.e######eEe#####..ee#####E.E",
    "llhe..ElE.h.l.eleeE.....llhhee..",
    "..we..eE..mE............Eeme....",
    "..E...ee..eE..........E.eede...E",
    ".l...........dE.#ee............#",
    "Ee.............e#e.e...........#",
    ".l..e.........................l#",
    ".E...e..........................",
    "................el..............",
    ".................l..............",
    ".......Em.....................xx",
    "......d..e....................Ek",
    "#l...E.........e#l.............e",
    "e...e...........el............le",
    "e.#.....xe........eEe#..ee#xxe.#",
    "d....e..ek.......dlded..Edde.k..",
    "oo....#o.ox...oE..E#.ekooooo....",
    "###...e#E..x..Ee..xx..Exx##e....",
    "HkHeeh#L..He..eH........HkkxeLLH",
    "eEx#lhe...eL..ee....l...ekxe..hL",
    "....me..eP....x.PP......Pe...P..",
    "....e.#EDD....EDDe..d....D..ee..",
    "......e#....ee#E##..dd......xk.#",
    "............E...E....m......E...",
    "..me............................",
    ".....l..............m...........",
    "......mm......................xe",
    "......dE........................",
    "#l...................m..........",
    "el..........m................m..",
    "................................",
    "................................",
};

float tile_platform_visual_height(float tileScale) {
    return (float)TILE_SOURCE_HEIGHT * tileScale;
}

SpriteTexture tile_create_platform_texture() {
    static std::vector<Pixel> pixels(TILE_SIZE * TILE_SOURCE_HEIGHT);

    for (int y = 0; y < TILE_SOURCE_HEIGHT; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            TileColor c = char_to_color(TILE_ROWS[y][x]);
            pixels[y * TILE_SIZE + x] = { c.r, c.g, c.b, c.a };
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = TILE_SIZE;
    frame.height = TILE_SOURCE_HEIGHT;

    return sprite_upload(frame);
}

SpriteTexture tile_create_degrade_texture(int stage) {
    static std::vector<Pixel> pixels[3];
    if (stage < 0) stage = 0;
    if (stage > 2) stage = 2;

    const char* const* rows = (stage == 0) ? DEGRADE_ROWS_0
                                          : (stage == 1) ? DEGRADE_ROWS_1 : DEGRADE_ROWS_2;
    pixels[stage].assign((size_t)DEGRADE_WIDTH * TILE_SOURCE_HEIGHT, { 0, 0, 0, 0 });

    for (int y = 0; y < TILE_SOURCE_HEIGHT; y++) {
        for (int x = 0; x < DEGRADE_WIDTH; x++) {
            TileColor c = char_to_color(rows[y][x]);
            pixels[stage][(size_t)y * DEGRADE_WIDTH + x] = { c.r, c.g, c.b, c.a };
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels[stage].data();
    frame.width = DEGRADE_WIDTH;
    frame.height = TILE_SOURCE_HEIGHT;

    return sprite_upload(frame);
}

SpriteTexture tile_create_spike_texture() {
    static std::vector<Pixel> pixels(TILE_SIZE * SPIKE_SOURCE_HEIGHT);

    for (int y = 0; y < SPIKE_SOURCE_HEIGHT; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            TileColor c = char_to_color(SPIKE_ROWS[y][x]);
            pixels[y * TILE_SIZE + x] = { c.r, c.g, c.b, c.a };
        }
    }

    SpriteFrame frame;
    frame.pixels = pixels.data();
    frame.width = TILE_SIZE;
    frame.height = SPIKE_SOURCE_HEIGHT;

    return sprite_upload(frame);
}

static void draw_scaffold(const SpriteTexture& tileTexture, float x, float y, float width,
                          float tileScale, float visibleFraction) {
    if (visibleFraction <= 0.0f) return;
    if (visibleFraction > 1.0f) visibleFraction = 1.0f;

    float tileDrawW = (float)tileTexture.width * tileScale;
    float tileDrawH = (float)tileTexture.height * tileScale;
    float sliceTop = y + tileDrawH * (1.0f - visibleFraction);
    float sliceBottom = y + tileDrawH;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, tileTexture.glTextureId);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    for (float tileX = x; tileX < x + width; tileX += tileDrawW) {
        float drawW = tileDrawW;
        if (tileX + drawW > x + width) drawW = (x + width) - tileX;
        float u = drawW / tileDrawW;
        float v0 = (sliceTop - y) / tileDrawH;
        float v1 = (sliceBottom - y) / tileDrawH;

        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, v0); glVertex2f(tileX, sliceTop);
            glTexCoord2f(u, v0);    glVertex2f(tileX + drawW, sliceTop);
            glTexCoord2f(u, v1);    glVertex2f(tileX + drawW, sliceBottom);
            glTexCoord2f(0.0f, v1); glVertex2f(tileX, sliceBottom);
        glEnd();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}

void tile_draw_platform(const SpriteTexture& tileTexture, float x, float y, float width, float height, float tileScale) {
    (void)height;
    draw_scaffold(tileTexture, x, y, width, tileScale, 1.0f);
}

void tile_draw_spike_platform(const SpriteTexture& spikeTexture, float x, float y, float width, float tileScale) {
    draw_scaffold(spikeTexture, x, y, width, tileScale, 1.0f);
}

void tile_draw_platform_pop(const SpriteTexture& tileTexture, float x, float y,
                             float width, float tileScale, float reveal, float alpha) {
    if (reveal <= 0.0f) return;
    if (reveal > 1.0f) reveal = 1.0f;

    float tileDrawW = (float)tileTexture.width * tileScale;
    float tileDrawH = (float)tileTexture.height * tileScale;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, tileTexture.glTextureId);
    glColor4f(1.0f, 1.0f, 1.0f, alpha);

    for (float tileX = x; tileX < x + width; tileX += tileDrawW) {
        float drawW = tileDrawW;
        if (tileX + drawW > x + width) drawW = (x + width) - tileX;
        float u = drawW / tileDrawW;

        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f);    glVertex2f(tileX, y);
            glTexCoord2f(u, 0.0f);       glVertex2f(tileX + drawW, y);
            glTexCoord2f(u, reveal);     glVertex2f(tileX + drawW, y + tileDrawH * reveal);
            glTexCoord2f(0.0f, reveal);  glVertex2f(tileX, y + tileDrawH * reveal);
        glEnd();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}

void tile_draw_platform_partial(const SpriteTexture& tileTexture, float x, float y,
                                 float width, float height, float tileScale,
                                 float visibleFraction) {
    (void)height;
    draw_scaffold(tileTexture, x, y, width, tileScale, visibleFraction);
}
