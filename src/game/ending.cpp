#include "ending.h"
#include "renderer.h"

#include <cmath>

static const float ENDING_TAU = 6.2831853f;
static const int ENDING_WARP_STARS = 170;

struct EndingCreditLine {
    const char* text;
    float scale;
    float r, g, b;
};

static const float CREDIT_HEADER_R = 0.55f;
static const float CREDIT_HEADER_G = 0.86f;
static const float CREDIT_HEADER_B = 1.0f;
static const float CREDIT_NAME_R = 0.94f;
static const float CREDIT_NAME_G = 0.97f;
static const float CREDIT_NAME_B = 1.0f;

static const EndingCreditLine ENDING_CREDITS[] = {
    { "PRINTFALL", 5.0f, 1.0f, 0.86f, 0.38f },
    { "A CYBORG PRINTER ODYSSEY", 2.0f, 0.66f, 0.93f, 1.0f },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "--- CREDITS ---", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "GAME DESIGN & PROGRAMMING", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "PRINTFALL DEV TEAM", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "PIXEL ART & ANIMATION", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "RIVETED STEEL & COPPER PIPES", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "HAZARD STRIPES & PRINTED SCAFFOLDS", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "BOSS MACHINES", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "THE PRINTER", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "THE EMBOSSER", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "INK HYDRA", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "THE SHREDDER", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "THE LASER POINTER", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "THE MORTAR POD", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "THE BORG CUBE", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "SOLDER CYBORGS", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "UNKNOWN RECRUITS OF THE CUBE", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "MUSIC & SOUND", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "THE SILENCE OF THE VOID", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "SPECIAL THANKS", 2.0f, CREDIT_HEADER_R, CREDIT_HEADER_G, CREDIT_HEADER_B },
    { "EVERY SOLDER CYBORG THAT FELL", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "AND EVERY PLATFORM THAT HELD", 1.75f, CREDIT_NAME_R, CREDIT_NAME_G, CREDIT_NAME_B },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "THE PRINTER IS AT PEACE", 2.0f, 0.55f, 1.0f, 0.64f },
    { "", 1.0f, 1.0f, 1.0f, 1.0f },
    { "THANK YOU FOR PLAYING", 2.5f, 1.0f, 0.90f, 0.55f },
};

static const float ENDING_CREDITS_START = 5.2f;
static const float ENDING_CREDITS_SPEED = 88.0f;

static float ending_clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float ending_hash01(unsigned int n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    n ^= n >> 16;
    return (float)(n & 0xFFFFFFu) / (float)0x1000000u;
}

static void ending_text(const char* text, float centerX, float y, float scale,
                        float r, float g, float b, float a) {
    if (a <= 0.0f || text[0] == '\0') return;
    float w = renderer_text_width(text, scale);
    renderer_draw_text_screen(text, centerX - w * 0.5f, y, scale, r, g, b, a);
}

static float ending_credit_height() {
    float h = 0.0f;
    int count = (int)(sizeof(ENDING_CREDITS) / sizeof(ENDING_CREDITS[0]));
    for (int i = 0; i < count; i++) {
        const EndingCreditLine& line = ENDING_CREDITS[i];
        h += (line.text[0] != '\0') ? 16.0f * line.scale + 10.0f : 16.0f;
    }
    return h;
}

// A warp-speed starfield: pixel stars stream outward from a vanishing point
// as the camera flies through deep space, with a soft nebula glow behind.
static void ending_draw_warp_field(float t, float w, float h) {
    // Deep space backdrop.
    renderer_draw_rect_screen(0.0f, 0.0f, w, h, 0.012f, 0.014f, 0.040f, 1.0f);

    // Drifting nebula glows.
    float nebPulse = 0.5f + 0.5f * std::sin(t * 0.35f);
    renderer_draw_circle_screen(w * 0.22f + std::sin(t * 0.18f) * 40.0f, h * 0.30f, 190.0f,
                                0.22f, 0.10f, 0.42f, 0.16f + 0.05f * nebPulse);
    renderer_draw_circle_screen(w * 0.80f + std::cos(t * 0.15f) * 40.0f, h * 0.62f, 210.0f,
                                0.08f, 0.22f, 0.40f, 0.15f + 0.05f * (1.0f - nebPulse));

    const float vx = w * 0.5f;
    const float vy = h * 0.44f;

    // Warm glow at the vanishing point (the light we are flying toward).
    renderer_draw_circle_screen(vx, vy, 86.0f, 0.30f, 0.42f, 0.80f, 0.10f);
    renderer_draw_circle_screen(vx, vy, 46.0f, 0.55f, 0.68f, 0.96f, 0.12f);
    renderer_draw_circle_screen(vx, vy, 18.0f, 0.90f, 0.95f, 1.0f, 0.16f);

    float camX = 0.0f, camY = 0.0f;
    renderer_get_camera(&camX, &camY);

    // Calm drift at first, accelerating to full warp as the credits roll.
    float warp = 0.40f + 0.60f * ending_clamp01((t - 1.2f) / 3.4f);
    float streakGain = ending_clamp01((t - 1.4f) / 3.0f);

    for (int i = 0; i < ENDING_WARP_STARS; i++) {
        unsigned int seed = (unsigned int)i * 2654435761u + 0x9E3779B9u;
        float ang = ending_hash01(seed) * ENDING_TAU;
        float speed = 0.30f + 0.70f * ending_hash01(seed ^ 0x51ED270Bu);
        float phase = ending_hash01(seed ^ 0x1B873593u);
        float u = std::fmod(phase + t * speed * warp, 1.0f);
        float dx = std::cos(ang) * w * 0.80f;
        float dy = std::sin(ang) * h * 0.80f;
        float r1 = u * u;
        float trail = (0.012f + 0.11f * u) * streakGain;
        float u0 = u - trail;
        if (u0 < 0.0f) u0 = 0.0f;
        float r0 = u0 * u0;
        float x1 = vx + dx * r1;
        float y1 = vy + dy * r1;
        float x0 = vx + dx * r0;
        float y0 = vy + dy * r0;

        float hue = ending_hash01(seed ^ 0xABCD1234u);
        float cr = 0.74f + 0.26f * hue;
        float cg = 0.84f + 0.16f * ending_hash01(seed ^ 0x13579BDFu);
        float cb = 1.0f;
        float a = 0.20f + 0.80f * u * u;

        float len = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        if (len > 2.5f) {
            renderer_draw_line(x0 + camX, y0 + camY, x1 + camX, y1 + camY,
                               1.0f + 2.4f * u, cr, cg, cb, a * 0.85f);
        } else {
            renderer_draw_circle_screen(x1, y1, 1.0f + 1.3f * u, cr, cg, cb, a);
        }
    }
}

// Expanding pixel firework bursts during the first seconds of the ending.
static void ending_draw_fireworks(float t, float w, float h, float camX, float camY) {
    const int BURSTS = 10;
    for (int f = 0; f < BURSTS; f++) {
        unsigned int seed = (unsigned int)f * 40503u + 17u;
        float start = 0.35f + (float)f * 0.46f + ending_hash01(seed) * 0.20f;
        float u = (t - start) / 1.35f;
        if (u <= 0.0f || u >= 1.0f) continue;
        float fx = w * (0.14f + 0.72f * ending_hash01(seed ^ 0x1111u));
        float fy = h * (0.12f + 0.40f * ending_hash01(seed ^ 0x2222u));
        float er = 10.0f + 86.0f * std::sqrt(u);
        float fade = (1.0f - u) * (1.0f - u);
        float cr = 0.55f + 0.45f * ending_hash01(seed ^ 0x3333u);
        float cg = 0.60f + 0.40f * ending_hash01(seed ^ 0x4444u);
        float cb = 0.55f + 0.45f * ending_hash01(seed ^ 0x5555u);
        unsigned int spinSeed = seed ^ 0x6666u;
        float spin = ending_hash01(spinSeed) * ENDING_TAU;

        if (fade > 0.02f) {
            renderer_draw_circle_screen(fx, fy, er * 0.55f, cr, cg, cb, 0.10f * fade);
            for (int k = 0; k < 14; k++) {
                float a = spin + (float)k * ENDING_TAU / 14.0f;
                float px = fx + std::cos(a) * er;
                float py = fy + std::sin(a) * er;
                renderer_draw_circle_screen(px, py, 3.2f, cr, cg, cb, 0.95f * fade);
                renderer_draw_line(fx + camX + std::cos(a) * er * 0.72f,
                                   fy + camY + std::sin(a) * er * 0.72f,
                                   px + camX, py + camY, 2.0f, cr, cg, cb, 0.55f * fade);
            }
            renderer_draw_circle_screen(fx, fy, 5.0f, 1.0f, 1.0f, 1.0f, 0.8f * fade);
        }
    }
}

void ending_draw(float t, int windowWidth, int windowHeight) {
    float w = (float)windowWidth;
    float h = (float)windowHeight;
    if (t < 0.0f) t = 0.0f;

    ending_draw_warp_field(t, w, h);

    float camX = 0.0f, camY = 0.0f;
    renderer_get_camera(&camX, &camY);

    // Final blow white-out, fading into the calm starfield.
    if (t < 1.2f) {
        float u = ending_clamp01(t / 1.2f);
        float a = (1.0f - u) * (1.0f - u);
        renderer_draw_rect_screen(0.0f, 0.0f, w, h, 1.0f, 0.98f, 0.92f, a * 0.92f);
        float ringR = 40.0f + 620.0f * u;
        renderer_draw_circle_screen(w * 0.5f, h * 0.44f, ringR, 0.65f, 0.92f, 1.0f, 0.30f * (1.0f - u));
    }

    // Celebration bursts early in the sequence.
    if (t > 0.3f && t < 6.2f) {
        ending_draw_fireworks(t, w, h, camX, camY);
    }

    // Title card: fades in, holds, then makes way for the credits.
    {
        float titleIn = ending_clamp01((t - 0.7f) / 0.7f);
        float titleOut = ending_clamp01((ENDING_CREDITS_START - 0.8f - t) / 0.7f);
        float titleA = titleIn * titleOut;
        if (titleA > 0.0f) {
            float rise = (1.0f - titleIn) * 22.0f;
            float cy = h * 0.40f + rise;
            ending_text("ALL BOSSES DEFEATED", w * 0.5f, cy - 52.0f, 3.0f, 1.0f, 0.86f, 0.38f, titleA);
            float ruleW = 230.0f * titleIn;
            renderer_draw_rect_screen(w * 0.5f - ruleW, cy + 14.0f, ruleW * 2.0f, 3.0f,
                                      1.0f, 0.86f, 0.38f, titleA * 0.9f);
            renderer_draw_rect_screen(w * 0.5f - ruleW, cy + 20.0f, ruleW * 2.0f, 1.0f,
                                      0.65f, 0.92f, 1.0f, titleA * 0.6f);
            ending_text("THE PRINTER IS SILENT", w * 0.5f, cy + 34.0f, 2.0f,
                        0.70f, 0.94f, 1.0f, titleA);
        }
    }

    // Scrolling credits crawl.
    float creditsH = ending_credit_height();
    float creditTime = t - ENDING_CREDITS_START;
    if (creditTime > 0.0f) {
        float y = h + 24.0f - creditTime * ENDING_CREDITS_SPEED;
        int count = (int)(sizeof(ENDING_CREDITS) / sizeof(ENDING_CREDITS[0]));
        for (int i = 0; i < count; i++) {
            const EndingCreditLine& line = ENDING_CREDITS[i];
            float lineH = (line.text[0] != '\0') ? 16.0f * line.scale + 10.0f : 16.0f;
            if (line.text[0] != '\0' && y < h && y + lineH > -24.0f) {
                float a = 1.0f;
                a *= ending_clamp01((h - y) / 80.0f);
                a *= ending_clamp01((y + lineH * 0.5f + 16.0f) / 46.0f);
                if (a > 0.0f) {
                    ending_text(line.text, w * 0.5f, y, line.scale,
                                line.r, line.g, line.b, a);
                }
            }
            y += lineH;
        }
    }

    // Restart prompt once the credits have rolled off the top.
    float creditsEnd = ENDING_CREDITS_START + (h + 24.0f + creditsH + 80.0f) / ENDING_CREDITS_SPEED;
    if (t > creditsEnd) {
        float since = t - creditsEnd;
        float pulse = 0.60f + 0.40f * std::sin(since * 4.0f);
        ending_text("PRESS R TO RESTART", w * 0.5f, h - 72.0f, 2.0f,
                    0.85f, 0.92f, 1.0f, ending_clamp01(since / 0.6f) * pulse);
    }
}
