#include "intro.h"

#include "../platform/platform.h"
#include "renderer.h"
#include "printer.h"
#include "tile.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

static const int STAR_COUNT = 460;
static const float STAR_Z_NEAR = 0.12f;
static const float STAR_Z_FAR = 16.0f;

static const float OPENING_DURATION = 4.0f;
static const float CRAWL_START = OPENING_DURATION;
static const float CRAWL_SPEED = 1.25f;      // lines per second
static const float CRAWL_TRAVEL = 10.5f;     // line-units from bottom to horizon
static const float ARRIVAL_DURATION = 6.5f;
static const float FLY_IN_DURATION = 3.0f;
static const float PRINT_START = 3.0f;
static const float PRINT_DURATION = 2.9f;

// Star Wars style story crawl. Lines are uppercase-wrapped to fit the screen.
// Empty strings act as paragraph breaks.
static const char* CRAWL_LINES[] = {
    "PRINTFALL",
    "EPISODE I - THE HOLY PRESS",
    "",
    "A LONG TIME AGO, IN A CYBORG REALITY",
    "BEYOND THE CHROME VEIL, THE MACHINE CHOIR",
    "RULES EVERY STAR. ITS PEOPLE ARE CREW.",
    "ITS GODS ARE ENGINES. ITS PRAYER IS WORK.",
    "",
    "ACROSS THE DARK BETWEEN WORLDS DRIFTS",
    "PRINTFALL-7, A COLOSSAL SPACE PRINTER",
    "BUILT TO PRINT NEW REALITIES LAYER BY",
    "LAYER FROM STARDUST AND SCRAP.",
    "",
    "AWAKE AFTER TEN THOUSAND YEARS, ITS",
    "GANTRIES STIR. ITS NOZZLE HUNGERS.",
    "IT HAS FOUND A DEAD WORLD AND BEGUN",
    "TO PRINT A SCAFFOLD TOWER TO THE SKY.",
    "",
    "YOU ARE A ROGUE COURIER IN A STOLEN",
    "POWER SUIT, ARMED WITH AN ARM BLASTER",
    "AND A PLASMA WHIP-SWORD. CLIMB THE PRESS.",
    "SHATTER ITS CORE. KILL THE STORY BEFORE",
    "IT IS PRINTED.",
};
static const int CRAWL_LINE_COUNT = (int)(sizeof(CRAWL_LINES) / sizeof(CRAWL_LINES[0]));

struct Star {
    float x, y, z;
    float r, g, b;
    float brightness;
};

struct StarField {
    Star stars[STAR_COUNT];
    unsigned int rng;
};

static unsigned int next_rand(StarField& field) {
    field.rng = field.rng * 1664525u + 1013904223u;
    return field.rng;
}

static float rand_unit(StarField& field) {
    return (float)(next_rand(field) & 0xFFFFFFu) / (float)0xFFFFFF;
}

static void init_starfield(StarField& field) {
    field.rng = 0x5EED1234u;
    for (int i = 0; i < STAR_COUNT; i++) {
        Star& s = field.stars[i];
        s.x = rand_unit(field) * 2.2f - 1.1f;
        s.y = rand_unit(field) * 2.2f - 1.1f;
        s.z = STAR_Z_NEAR + rand_unit(field) * (STAR_Z_FAR - STAR_Z_NEAR);
        float tint = rand_unit(field);
        if (tint < 0.62f) {
            s.r = 0.90f; s.g = 0.94f; s.b = 1.0f;      // blue-white
        } else if (tint < 0.82f) {
            s.r = 1.0f; s.g = 1.0f; s.b = 1.0f;        // pure white
        } else if (tint < 0.94f) {
            s.r = 1.0f; s.g = 0.82f; s.b = 0.58f;      // warm
        } else {
            s.r = 0.55f; s.g = 0.85f; s.b = 1.0f;      // cyan
        }
        s.brightness = 0.55f + rand_unit(field) * 0.45f;
    }
}

static void respawn_star(StarField& field, Star& s) {
    s.x = rand_unit(field) * 2.2f - 1.1f;
    s.y = rand_unit(field) * 2.2f - 1.1f;
    s.z = STAR_Z_FAR;
    s.brightness = 0.55f + rand_unit(field) * 0.45f;
}

struct CameraFlight {
    float roll;
    float yaw;
    float pitch;
};

static void project_star(const Star& s, float z, const CameraFlight& cam,
                          float centerX, float centerY, float focal,
                          float* outX, float* outY) {
    float cr = std::cos(cam.roll);
    float sr = std::sin(cam.roll);
    float rx = s.x * cr - s.y * sr;
    float ry = s.x * sr + s.y * cr;
    // Camera yaw/pitch act like lateral offsets growing with depth.
    float px = rx / z + cam.yaw;
    float py = ry / z + cam.pitch;
    *outX = centerX + px * focal;
    *outY = centerY + py * focal;
}

static void update_and_draw_stars(StarField& field, float dt, float speed, const CameraFlight& cam,
                                   int width, int height, float brightnessScale) {
    float centerX = (float)width * 0.5f;
    float centerY = (float)height * 0.5f;
    float focal = (float)height * 0.66f;

    float streakZ = std::max(0.0f, speed * dt * 0.85f);
    float thicknessBoost = std::max(0.0f, (speed - 6.0f) * 0.05f);

    for (int i = 0; i < STAR_COUNT; i++) {
        Star& s = field.stars[i];
        s.z -= speed * dt;
        if (s.z <= STAR_Z_NEAR) {
            respawn_star(field, s);
        }

        float nearFade = std::min(1.0f, (s.z - STAR_Z_NEAR) / 0.5f);
        float farFade = std::min(1.0f, (STAR_Z_FAR - s.z) / 4.0f);
        float alpha = std::min(1.0f, 1.35f / s.z) * s.brightness * nearFade * farFade * brightnessScale;
        if (alpha <= 0.01f) continue;

        float x0, y0, x1, y1;
        float z0 = s.z;
        float z1 = s.z + streakZ;
        if (z1 > STAR_Z_FAR) z1 = STAR_Z_FAR;

        project_star(s, z0, cam, centerX, centerY, focal, &x0, &y0);
        project_star(s, z1, cam, centerX, centerY, focal, &x1, &y1);

        // Skip stars far outside the screen.
        float margin = 160.0f;
        if ((x0 < -margin && x1 < -margin) || (x0 > width + margin && x1 > width + margin) ||
            (y0 < -margin && y1 < -margin) || (y0 > height + margin && y1 > height + margin)) {
            continue;
        }

        float thickness = std::min(5.5f, 1.0f / s.z * 2.2f + 0.5f + thicknessBoost);
        renderer_draw_line(x1, y1, x0, y0, thickness, s.r, s.g, s.b, std::min(1.0f, alpha + thicknessBoost * 0.05f));
    }
}

static float smoothstep01(float t) {
    t = std::max(0.0f, std::min(1.0f, t));
    return t * t * (3.0f - 2.0f * t);
}

static void draw_centered(const char* text, float centerX, float y, float scale,
                          float r, float g, float b, float a) {
    float w = renderer_text_width(text, scale);
    renderer_draw_text_screen(text, centerX - w * 0.5f, y, scale, r, g, b, a);
}

static void draw_gantry_row(const PrinterSpriteSet& sprites, float y, float alpha, float scale) {
    if (alpha <= 0.0f) return;
    float tileW = sprites.gantryTileWidth * scale;
    float tileH = sprites.gantryTileHeight * scale;
    for (int i = 0; i < 23; i++) {
        float x = (float)i * tileW;
        // sprite_draw_screen has no tint/alpha parameter; draw a dark overlay
        // after the row instead to fade it in.
        sprite_draw_screen(sprites.gantryTile, x, y, scale, false);
    }
    (void)tileH;
}

bool intro_play(PlatformWindow* window, const PrinterSpriteSet& printerSprites,
                const SpriteTexture& tileTexture) {
    StarField field;
    init_starfield(field);

    double lastTime = platform_get_time_seconds();
    float time = 0.0f;

    // Optional seek for testing: PRINTFALL_INTRO_SEEK=seconds
    if (const char* seek = getenv("PRINTFALL_INTRO_SEEK")) {
        float seekTime = (float)atof(seek);
        if (seekTime > 0.0f) time = seekTime;
    }

    const float crawlDuration = (float)(CRAWL_LINE_COUNT - 1 + CRAWL_TRAVEL) / CRAWL_SPEED;
    const float arrivalStart = CRAWL_START + crawlDuration;

    while (platform_pump_events(window)) {
        double now = platform_get_time_seconds();
        float dt = (float)(now - lastTime);
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;
        time += dt;

        int width, height;
        platform_get_window_size(window, &width, &height);
        const InputState& input = platform_get_input(window);

        if (input.jumpPressed || input.pausePressed || input.restartPressed) {
            return true; // skip intro
        }

        float arrivalT = time - arrivalStart;
        bool inArrival = arrivalT >= 0.0f;
        float flyIn = inArrival ? smoothstep01(arrivalT / FLY_IN_DURATION) : 0.0f;
        float warp = inArrival ? smoothstep01(arrivalT / 1.1f) : 0.0f;
        float printT = inArrival ? std::max(0.0f, arrivalT - PRINT_START) / PRINT_DURATION : 0.0f;
        printT = std::max(0.0f, std::min(1.0f, printT));

        if (inArrival && arrivalT >= ARRIVAL_DURATION) {
            return true;
        }

        renderer_begin_frame(width, height, 0.0f, 0.0f);

        // Deep space background.
        renderer_draw_rect_screen(0.0f, 0.0f, (float)width, (float)height, 0.015f, 0.017f, 0.035f, 1.0f);

        float centerX = (float)width * 0.5f;
        float centerY = (float)height * 0.5f;

        // --- Flight camera: gentle banking and sway, more intense at arrival ---
        CameraFlight cam;
        float flightT = time;
        cam.roll = std::sin(flightT * 0.23f) * 0.16f + std::sin(flightT * 0.07f) * 0.08f;
        cam.yaw = std::sin(flightT * 0.19f) * 0.045f;
        cam.pitch = std::cos(flightT * 0.15f) * 0.035f;
        if (inArrival) {
            cam.roll += std::sin(arrivalT * 0.9f) * 0.10f * warp;
        }

        // Star speed: lazy cruise during story, warp during arrival, settle while printing.
        float starSpeed = 3.2f;
        if (inArrival) {
            float warpSpeed = 3.2f + 34.0f * warp;
            float settle = smoothstep01((arrivalT - PRINT_START) / 1.2f);
            starSpeed = warpSpeed * (1.0f - settle) + 9.0f * settle;
        }

        float starBrightness = 1.0f;
        if (time < CRAWL_START) {
            starBrightness = 0.22f + 0.25f * smoothstep01(time / 2.5f);
        }

        // Subtle nebula glows + distant planet for parallax depth.
        float rollShift = cam.roll * 260.0f;
        float yawShift = cam.yaw * 380.0f;
        float pitchShift = cam.pitch * 380.0f;
        if (time >= CRAWL_START - 0.8f) {
            float nebA = std::min(1.0f, (time - (CRAWL_START - 0.8f)) / 1.5f);

            // Soft layered nebula glows (stacked low-alpha discs).
            struct Glow { float x, y, radius, r, g, b, a; };
            Glow glows[3] = {
                { width * 0.18f + rollShift - yawShift, height * 0.28f + pitchShift, 260.0f, 0.10f, 0.16f, 0.36f, 0.055f },
                { width * 0.80f + rollShift - yawShift, height * 0.68f + pitchShift, 220.0f, 0.22f, 0.10f, 0.30f, 0.045f },
                { width * 0.62f + rollShift * 0.5f, height * 0.22f + pitchShift, 150.0f, 0.08f, 0.28f, 0.34f, 0.040f },
            };
            for (const Glow& gl : glows) {
                for (int layer = 0; layer < 5; layer++) {
                    float k = 1.0f - (float)layer * 0.17f;
                    renderer_draw_circle(gl.x, gl.y, gl.radius * k, gl.r, gl.g, gl.b, gl.a * nebA * 2.2f);
                }
            }

            // Distant ringed-looking planet: dark disc with a lit crescent rim.
            float planetX = width * 0.16f - rollShift * 0.5f - yawShift * 0.4f;
            float planetY = height * 0.30f + pitchShift * 0.5f;
            float planetR = std::min(width, height) * 0.17f;
            renderer_draw_circle(planetX, planetY, planetR, 0.07f, 0.09f, 0.16f, 0.9f * nebA);
            renderer_draw_circle(planetX - planetR * 0.12f, planetY - planetR * 0.12f,
                                 planetR * 0.94f, 0.14f, 0.18f, 0.30f, 0.6f * nebA);
            renderer_draw_circle(planetX, planetY, planetR * 0.88f, 0.055f, 0.075f, 0.13f, 0.9f * nebA);
        }

        // Vanishing-point glow straight ahead.
        float coreGlow = inArrival ? 0.35f + 0.55f * warp : 0.10f;
        renderer_draw_circle(centerX - yawShift * 0.6f, centerY + pitchShift * 0.6f, 190.0f,
                             0.10f, 0.26f, 0.42f, 0.22f * coreGlow);
        renderer_draw_circle(centerX - yawShift * 0.6f, centerY + pitchShift * 0.6f, 70.0f,
                             0.45f, 0.80f, 1.0f, 0.20f * coreGlow);

        // 3D star streaks.
        update_and_draw_stars(field, dt, starSpeed, cam, width, height, starBrightness);

        // ================= OPENING CARD =================
        if (time < CRAWL_START) {
            float fadeIn = smoothstep01(time / 0.7f);
            float fadeOut = smoothstep01((OPENING_DURATION - time) / 0.8f);
            float a = std::min(fadeIn, fadeOut);
            draw_centered("A LONG TIME AGO...", centerX, centerY - 46.0f, 2.2f,
                          0.62f, 0.82f, 1.0f, a);
            draw_centered("IN A GALAXY OF CHROME AND CODE...", centerX, centerY + 18.0f, 1.5f,
                          0.62f, 0.82f, 1.0f, a);
        }

        // ================= STORY CRAWL =================
        if (time >= CRAWL_START && !inArrival) {
            float horizonY = (float)height * 0.19f;
            float bottomY = (float)height + 14.0f;
            float travelPx = bottomY - horizonY;
            float scroll = (time - CRAWL_START) * CRAWL_SPEED;

            for (int i = 0; i < CRAWL_LINE_COUNT; i++) {
                const char* text = CRAWL_LINES[i];
                if (text[0] == '\0') continue;

                float p = (scroll - (float)i) / CRAWL_TRAVEL;
                if (p < 0.0f || p >= 1.0f) continue;

                float depth = 1.0f - p;
                float y = horizonY + travelPx * std::pow(depth, 1.35f);
                float scaleFactor = std::pow(depth, 0.38f);
                float alpha = 1.0f;
                if (p > 0.66f) {
                    alpha = 1.0f - smoothstep01((p - 0.66f) / 0.34f);
                }

                float baseScale = 1.72f * scaleFactor;
                float r = 1.0f, g = 0.84f, b = 0.30f;
                if (i == 0) {
                    baseScale *= 1.85f;
                    r = 1.0f; g = 0.93f; b = 0.55f;
                } else if (i == 1) {
                    baseScale *= 1.05f;
                    r = 0.72f; g = 0.86f; b = 1.0f;
                }
                // Slight trapezoid squeeze at the far end for a crawl feel.
                float scaleX = baseScale * (0.80f + 0.20f * depth);
                float scaleY = baseScale * 1.08f;
                renderer_draw_text_perspective(text, centerX + yawShift * 0.2f, y,
                                               scaleX, scaleY, r, g, b, alpha);
            }
        }

        // ================= PRINTER ARRIVAL & PLATFORM PRINT =================
        if (inArrival) {
            // Engine glow grows from the vanishing point.
            float glowR = 26.0f + flyIn * 210.0f;
            float pulse = 0.85f + 0.15f * std::sin(arrivalT * 14.0f);
            renderer_draw_circle(centerX, centerY - 80.0f * flyIn + 120.0f * (1.0f - flyIn), glowR * 1.6f,
                                 0.15f, 0.55f, 0.85f, 0.20f * pulse);
            renderer_draw_circle(centerX, centerY - 80.0f * flyIn + 120.0f * (1.0f - flyIn), glowR * 0.8f,
                                 0.55f, 0.90f, 1.0f, 0.26f * pulse);
            renderer_draw_circle(centerX, centerY - 80.0f * flyIn + 120.0f * (1.0f - flyIn), glowR * 0.35f,
                                 1.0f, 0.95f, 0.80f, 0.30f * pulse);

            // Gantry guide fades in across the top as the head locks onto it.
            float gantryAlpha = smoothstep01((flyIn - 0.55f) / 0.35f);
            if (gantryAlpha > 0.0f) {
                draw_gantry_row(printerSprites, 0.0f, gantryAlpha, 2.0f);
                if (gantryAlpha < 1.0f) {
                    renderer_draw_rect_screen(0.0f, 0.0f, (float)width, PRINTER_GANTRY_HEIGHT,
                                              0.015f, 0.017f, 0.035f, 1.0f - gantryAlpha);
                }
            }

            // Print head flies in from the distant vanishing point to its
            // in-game position: centered, top at PRINTER_HEAD_TOP_OFFSET.
            float startScale = 0.06f;
            float endScale = 2.0f;
            float headScale = startScale * std::pow(endScale / startScale, flyIn);
            float headW = printerSprites.headWidth * headScale;
            float headH = printerSprites.headHeight * headScale;
            float startY = centerY - headH * 0.5f;
            float endY = PRINTER_HEAD_TOP_OFFSET;
            float headY = startY + (endY - startY) * flyIn;
            float headX = centerX - headW * 0.5f;

            // Thruster flare behind the approaching head.
            float flareAlpha = (1.0f - smoothstep01((flyIn - 0.7f) / 0.3f));
            if (flareAlpha > 0.0f) {
                renderer_draw_circle(centerX, headY + headH * 0.55f + 20.0f * headScale,
                                     headW * 0.9f, 0.35f, 0.80f, 1.0f, 0.35f * flareAlpha);
                renderer_draw_circle(centerX, headY + headH * 0.55f + 8.0f * headScale,
                                     headW * 0.45f, 1.0f, 0.85f, 0.55f, 0.45f * flareAlpha);
            }

            sprite_draw_screen(printerSprites.head, headX, headY, headScale, false);

            // Core is closed during flight.
            float coreScale = headScale;
            float coreX = centerX - 10.0f * coreScale;
            float coreY = headY + 14.0f * coreScale;
            sprite_draw_screen(printerSprites.core[(int)BossCoreFrame::Closed], coreX, coreY,
                               coreScale, false);

            // The printer prints the whole starting platform, bottom-up, before
            // gameplay begins.
            if (arrivalT >= PRINT_START) {
                float platformScale = 2.0f;
                float platformHeight = tile_platform_visual_height(platformScale);
                float platformY = 70.0f + (float)height * 0.5f; // matches starting floor on screen
                float platformWidth = (float)width;

                tile_draw_platform_partial(tileTexture, 0.0f, platformY, platformWidth,
                                           platformHeight, platformScale, printT);

                float nozzleY = PRINTER_NOZZLE_OFFSET_Y;
                float sliceTop = platformY + platformHeight * (1.0f - printT);

                if (printT < 1.0f && sliceTop > nozzleY) {
                    float beamLen = sliceTop - nozzleY;
                    renderer_draw_rect_screen(centerX - 3.0f, nozzleY, 6.0f, beamLen,
                                              0.35f, 0.9f, 1.0f, 0.35f);
                    renderer_draw_rect_screen(centerX - 1.25f, nozzleY, 2.5f, beamLen,
                                              0.85f, 1.0f, 1.0f, 0.9f);

                    // Hot printed edge along the growing platform.
                    renderer_draw_rect_screen(0.0f, sliceTop - 3.0f, platformWidth, 6.0f,
                                              0.45f, 0.95f, 1.0f, 0.55f);
                    renderer_draw_rect_screen(0.0f, sliceTop - 1.5f, platformWidth, 3.0f,
                                              0.9f, 1.0f, 1.0f, 0.95f);

                    // Flying ink sparks around the print line.
                    for (int s = 0; s < 14; s++) {
                        float seed = (float)s * 127.31f;
                        float sx = centerX + std::sin(arrivalT * 9.0f + seed) * (60.0f + (float)(s * 23));
                        float sy = sliceTop - std::fabs(std::sin(arrivalT * 13.0f + seed)) * 26.0f;
                        float size = 2.0f + (float)(s % 3) * 1.5f;
                        renderer_draw_rect_screen(sx - size * 0.5f, sy - size * 0.5f, size, size,
                                                  0.7f, 1.0f, 1.0f, 0.85f);
                    }
                }

                // Completion glint along the finished deck.
                if (printT >= 1.0f) {
                    float doneT = std::min(1.0f, (arrivalT - PRINT_START - PRINT_DURATION) / 0.5f);
                    float glint = 1.0f - doneT;
                    renderer_draw_rect_screen(0.0f, platformY - 2.0f, platformWidth, 4.0f,
                                              0.8f, 1.0f, 1.0f, 0.85f * glint);
                }
            }
        }

        // Skip hint.
        float hintA = 0.45f + 0.2f * std::sin(time * 3.0f);
        draw_centered("SPACE: SKIP", centerX, (float)height - 26.0f, 1.2f,
                      0.75f, 0.82f, 0.95f, hintA);

        // Final fade to white at the very end to hand off into the game.
        if (inArrival && arrivalT > ARRIVAL_DURATION - 0.55f) {
            float fade = smoothstep01((arrivalT - (ARRIVAL_DURATION - 0.55f)) / 0.55f);
            renderer_draw_rect_screen(0.0f, 0.0f, (float)width, (float)height,
                                      0.92f, 0.98f, 1.0f, fade);
        }

        platform_swap_buffers(window);
    }

    return false;
}
