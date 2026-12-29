#pragma once

static const int STARFIELD_STAR_COUNT = 230;

struct StarfieldStar {
    float x;             // 0..1 across the window width
    float y;             // 0..1 within its parallax tile
    float size;          // pixel size (2..4 px)
    float r, g, b;
    float alpha;
    float twinkleSpeed;
    float twinklePhase;
    float parallax;      // 0 = infinitely far, 1 = moves with the world
    bool sparkle;        // draws a small four-point cross
};

struct Starfield {
    StarfieldStar stars[STARFIELD_STAR_COUNT];
};

Starfield starfield_create(unsigned int seed = 0xC0FFEE42u);

// Draws the deep-space backdrop in screen space: a dark vertical gradient,
// slow drifting nebula glows and three parallax layers of twinkling pixel
// stars that scroll as the camera climbs. Call right after renderer_begin_frame.
void starfield_draw(const Starfield& field, float cameraY, float elapsedTime,
                    int width, int height);
