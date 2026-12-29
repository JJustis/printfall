#include "checkpoint_sprites.h"

#include <cstring>
#include <vector>

static const int CP_SOURCE_W = 16;
static const int CP_SOURCE_H = 24;

static const char* CP_idleA[CP_SOURCE_H] = {
    "...........y....",
    "...........d....",
    ".##############.",
    ".#lhhhhllmmmdd#.",
    ".#llmmmmmmmmym#.",
    ".#mttttttttttm#.",
    ".#mttttttttttm#.",
    ".#mttttttttttm#.",
    ".#mtTttttttttm#.",
    ".#mttTtttttttm#.",
    ".#mtTttTtttttm#.",
    ".#mttttttttttm#.",
    ".#dmdmdmdmdmdm#.",
    ".#llmmmddodoyo#.",
    ".##############.",
    "#lhhhhhhlllllll#",
    "#hmhmhmhmhmhmhm#",
    "#mdmdmdmdmdmdmd#",
    "#oddddddddddddo#",
    ".D..#mmmmmm#..D.",
    "DP..#dddddd#...D",
    "D...#ododod#...D",
    "PD..########..D.",
    "..#dd#....#dd#..",
};

static const char* CP_idleB[CP_SOURCE_H] = {
    "...........r....",
    "...........d....",
    ".##############.",
    ".#lhhhhllmmmdd#.",
    ".#llmmmmmmmmom#.",
    ".#mttttttttttm#.",
    ".#mttttttttttm#.",
    ".#mttttttttttm#.",
    ".#mtTttttttttm#.",
    ".#mttTtttttttm#.",
    ".#mtTttttttttm#.",
    ".#mttttttttttm#.",
    ".#dmdmdmdmdmdm#.",
    ".#llmmmddododo#.",
    ".##############.",
    "#lhhhhhhlllllll#",
    "#hmhmhmhmhmhmhm#",
    "#mdmdmdmdmdmdmd#",
    "#oddddddddddddo#",
    ".D..#mmmmmm#..D.",
    "DP..#dddddd#...D",
    "D...#ododod#...D",
    "PD..########..D.",
    "..#dd#....#dd#..",
};

static const char* CP_actA[CP_SOURCE_H] = {
    "...........G....",
    "...........d....",
    ".##############.",
    ".#lhhhhllmmmdd#.",
    ".#llmmmmmmmmGm#.",
    ".#mggggggggggm#.",
    ".#mgggggggGGgm#.",
    ".#mggggggGGggm#.",
    ".#mgGgggGGgggm#.",
    ".#mgGGgGGggggm#.",
    ".#mggGGGgggggm#.",
    ".#mggggggggggm#.",
    ".#dmdmdmdmdmdm#.",
    ".#llmmmddodoYo#.",
    ".##############.",
    "#lhhhhhhlllllll#",
    "#hmhmhmhmhmhmhm#",
    "#mdmdmdmdmdmdmd#",
    "#oddddddddddddo#",
    ".D..#mmmmmm#..D.",
    "DP..#dddddd#...D",
    "D...#ododod#...D",
    "PD..########..D.",
    "..#dd#....#dd#..",
};

static const char* CP_actB[CP_SOURCE_H] = {
    "...........w....",
    "...........d....",
    ".##############.",
    ".#lhhhhllmmmdd#.",
    ".#llmmmmmmmmwm#.",
    ".#mggggggggggm#.",
    ".#mgggggggwwgm#.",
    ".#mggggggwGggm#.",
    ".#mgGgggGggggm#.",
    ".#mgGGgGgggggm#.",
    ".#mggGwGgggggm#.",
    ".#mggggggggggm#.",
    ".#dmdmdmdmdmdm#.",
    ".#llmmmddodoyo#.",
    ".##############.",
    "#lhhhhhhlllllll#",
    "#hmhmhmhmhmhmhm#",
    "#mdmdmdmdmdmdmd#",
    "#oddddddddddddo#",
    ".D..#mmmmmm#..D.",
    "DP..#dddddd#...D",
    "D...#ododod#...D",
    "PD..########..D.",
    "..#dd#....#dd#..",
};
static Pixel cp_char_to_color(char c) {
    switch (c) {
        case '#': return { 18, 20, 28, 255 };
        case 'd': return { 54, 60, 78, 255 };
        case 'm': return { 88, 96, 120, 255 };
        case 'l': return { 132, 142, 170, 255 };
        case 'h': return { 186, 198, 224, 255 };
        case 'w': return { 255, 244, 220, 255 };
        case 'o': return { 24, 26, 36, 255 };
        case 'P': return { 150, 100, 62, 255 };
        case 'L': return { 196, 142, 86, 255 };
        case 'H': return { 242, 198, 132, 255 };
        case 'D': return { 104, 66, 42, 255 };
        case 't': return { 20, 52, 62, 255 };
        case 'T': return { 44, 108, 118, 255 };
        case 'c': return { 90, 220, 240, 255 };
        case 'G': return { 140, 245, 160, 255 };
        case 'g': return { 28, 86, 66, 255 };
        case 'y': return { 250, 210, 90, 255 };
        case 'Y': return { 255, 240, 170, 255 };
        case 'R': return { 220, 70, 60, 255 };
        case 'r': return { 120, 34, 30, 255 };
        default:  return { 0, 0, 0, 0 };
    }
}

static SpriteTexture build_frame(const char* const rows[CP_SOURCE_H]) {
    static std::vector<std::vector<Pixel>> keepAlive; // pixel buffers must outlive upload call
    std::vector<Pixel> pixels(CP_SOURCE_W * CP_SOURCE_H);

    for (int row = 0; row < CP_SOURCE_H; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < CP_SOURCE_W; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[row * CP_SOURCE_W + col] = cp_char_to_color(c);
        }
    }

    keepAlive.push_back(std::move(pixels));

    SpriteFrame frame;
    frame.pixels = keepAlive.back().data();
    frame.width = CP_SOURCE_W;
    frame.height = CP_SOURCE_H;

    return sprite_upload(frame);
}

CheckpointSpriteSet checkpoint_sprites_load() {
    CheckpointSpriteSet set;
    set.width = CP_SOURCE_W;
    set.height = CP_SOURCE_H;
    set.idle[0] = build_frame(CP_idleA);
    set.idle[1] = build_frame(CP_idleB);
    set.active[0] = build_frame(CP_actA);
    set.active[1] = build_frame(CP_actB);
    return set;
}

const SpriteTexture& checkpoint_sprites_get_frame(const CheckpointSpriteSet& set, bool active, float time) {
    int frame = active ? ((int)(time / 0.22f) % 2) : ((int)(time / 0.6f) % 2);
    return active ? set.active[frame] : set.idle[frame];
}
