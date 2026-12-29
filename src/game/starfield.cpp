#include "starfield.h"

#include <cmath>

#include "renderer.h"

static unsigned int sf_next(unsigned int& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

static float sf_unit(unsigned int& state) {
    return (float)(sf_next(state) & 0xFFFFFFu) / (float)0xFFFFFF;
}

Starfield starfield_create(unsigned int seed) {
    Starfield field = {};
    unsigned int state = seed ? seed : 0xC0FFEE42u;

    for (int i = 0; i < STARFIELD_STAR_COUNT; i++) {
        StarfieldStar& s = field.stars[i];
        s.x = sf_unit(state);
        s.y = sf_unit(state);

        float layer = sf_unit(state);
        float sizeRoll = sf_unit(state);
        float tint = sf_unit(state);

        if (layer < 0.56f) {
            // Far dust: tiny, dim, barely moves.
            s.parallax = 0.06f + sf_unit(state) * 0.06f;
            s.size = 2.0f;
            s.alpha = 0.30f + sf_unit(state) * 0.35f;
        } else if (layer < 0.87f) {
            // Mid layer.
            s.parallax = 0.18f + sf_unit(state) * 0.10f;
            s.size = (sizeRoll < 0.65f) ? 2.0f : 3.0f;
            s.alpha = 0.50f + sf_unit(state) * 0.35f;
        } else {
            // Near layer: bigger, brighter and scrolling fastest.
            s.parallax = 0.38f + sf_unit(state) * 0.14f;
            s.size = (sizeRoll < 0.5f) ? 3.0f : 4.0f;
            s.alpha = 0.75f + sf_unit(state) * 0.25f;
        }

        if (tint < 0.58f) {
            s.r = 0.86f; s.g = 0.92f; s.b = 1.0f;      // blue-white
        } else if (tint < 0.80f) {
            s.r = 1.0f;  s.g = 1.0f;  s.b = 1.0f;      // pure white
        } else if (tint < 0.93f) {
            s.r = 1.0f;  s.g = 0.84f; s.b = 0.62f;     // warm
        } else {
            s.r = 0.55f; s.g = 0.86f; s.b = 1.0f;      // cyan
        }

        s.twinkleSpeed = 0.6f + sf_unit(state) * 1.9f;
        s.twinklePhase = sf_unit(state) * 6.2831853f;
        s.sparkle = (layer >= 0.87f) && (sf_unit(state) < 0.30f);
    }

    return field;
}

static void draw_soft_glow(float cx, float cy, float radius,
                           float r, float g, float b) {
    // Stacked translucent discs read as a soft, pixel-friendly bloom.
    renderer_draw_circle_screen(cx, cy, radius, r, g, b, 0.022f);
    renderer_draw_circle_screen(cx, cy, radius * 0.72f, r, g, b, 0.028f);
    renderer_draw_circle_screen(cx, cy, radius * 0.46f, r, g, b, 0.034f);
    renderer_draw_circle_screen(cx, cy, radius * 0.24f, r, g, b, 0.040f);
}

void starfield_draw(const Starfield& field, float cameraY, float elapsedTime,
                    int width, int height) {
    float w = (float)width;
    float h = (float)height;

    // Deep-space base: subtle vertical gradient from navy (top) to near-black.
    const float topR = 0.026f, topG = 0.030f, topB = 0.062f;
    const float botR = 0.010f, botG = 0.012f, botB = 0.030f;
    const int BANDS = 8;
    for (int i = 0; i < BANDS; i++) {
        float t = (float)i / (float)(BANDS - 1);
        float bandY = (float)i * h / (float)BANDS;
        float bandH = h / (float)BANDS + 1.0f;
        renderer_draw_rect_screen(0.0f, bandY, w, bandH,
                                  topR + (botR - topR) * t,
                                  topG + (botG - topG) * t,
                                  topB + (botB - topB) * t, 1.0f);
    }

    // Distant nebula clouds drifting very slowly for depth.
    float nebTile = h + 680.0f;
    struct Nebula {
        float fx, fy, radius, r, g, b, drift;
    };
    const Nebula nebulae[3] = {
        { 0.16f, 0.18f, 300.0f, 0.30f, 0.20f, 0.58f, 3.0f },
        { 0.84f, 0.58f, 250.0f, 0.48f, 0.18f, 0.44f, 2.2f },
        { 0.52f, 0.86f, 210.0f, 0.14f, 0.38f, 0.50f, 1.6f },
    };
    for (const Nebula& n : nebulae) {
        float ny = std::fmod(n.fy * nebTile - cameraY * 0.025f + elapsedTime * n.drift, nebTile);
        if (ny < 0.0f) ny += nebTile;
        ny -= 340.0f;
        float nx = n.fx * w + std::sin(elapsedTime * 0.05f + n.fx * 9.0f) * 18.0f;
        draw_soft_glow(nx, ny, n.radius, n.r, n.g, n.b);
    }

    // Parallax star layers.
    float tileH = h + 60.0f;
    for (int i = 0; i < STARFIELD_STAR_COUNT; i++) {
        const StarfieldStar& s = field.stars[i];

        float y = std::fmod(s.y * tileH - cameraY * s.parallax, tileH);
        if (y < 0.0f) y += tileH;
        y -= 30.0f;
        if (y < -8.0f || y > h + 8.0f) continue;

        float x = std::floor(s.x * w);
        float py = std::floor(y);
        float twinkle = 0.72f + 0.28f * std::sin(elapsedTime * s.twinkleSpeed + s.twinklePhase);
        float a = s.alpha * twinkle;

        if (s.size >= 3.0f) {
            // Soft halo behind the brighter stars.
            renderer_draw_rect_screen(x - 2.0f, py - 2.0f, s.size + 4.0f, s.size + 4.0f,
                                      s.r, s.g, s.b, a * 0.14f);
        }

        if (s.sparkle) {
            float cx = x + s.size * 0.5f - 1.0f;
            float cy = py + s.size * 0.5f - 1.0f;
            float arm = 3.0f + 2.0f * twinkle;
            renderer_draw_rect_screen(cx, cy - arm, 2.0f, arm * 2.0f + 2.0f,
                                      s.r, s.g, s.b, a * 0.55f);
            renderer_draw_rect_screen(cx - arm, cy, arm * 2.0f + 2.0f, 2.0f,
                                      s.r, s.g, s.b, a * 0.55f);
        }

        renderer_draw_rect_screen(x, py, s.size, s.size, s.r, s.g, s.b, a);
    }
}
