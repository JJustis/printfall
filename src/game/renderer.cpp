#include "renderer.h"

#include <GL/gl.h>
#include <algorithm>
#include <cctype>
#include <cmath>

static float g_cameraX = 0.0f;
static float g_cameraY = 0.0f;

void renderer_begin_frame(int windowWidth, int windowHeight, float cameraX, float cameraY) {
    g_cameraX = cameraX;
    g_cameraY = cameraY;

    glViewport(0, 0, windowWidth, windowHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Pixel coordinates, origin top-left, y increases downward.
    glOrtho(0.0, (double)windowWidth, (double)windowHeight, 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    // Translate the world opposite the camera so (cameraX, cameraY) is centered.
    glTranslatef(-cameraX, -cameraY, 0.0f);

    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void renderer_draw_rect(float x, float y, float width, float height,
                         float r, float g, float b, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + width, y);
        glVertex2f(x + width, y + height);
        glVertex2f(x, y + height);
    glEnd();

    glDisable(GL_BLEND);
}

void renderer_draw_circle(float centerX, float centerY, float radius,
                           float r, float g, float b, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(centerX, centerY);
        const int segments = 40;
        for (int i = 0; i <= segments; i++) {
            float angle = (float)i / (float)segments * 6.2831853f;
            glVertex2f(centerX + std::cos(angle) * radius, centerY + std::sin(angle) * radius);
        }
    glEnd();

    glDisable(GL_BLEND);
}

void renderer_draw_triangle(float x1, float y1, float x2, float y2, float x3, float y3,
                             float r, float g, float b, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glVertex2f(x3, y3);
    glEnd();

    glDisable(GL_BLEND);
}

void renderer_draw_line(float x1, float y1, float x2, float y2, float thickness,
                         float r, float g, float b, float a) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.001f) return;

    float nx = -dy / length * thickness * 0.5f;
    float ny = dx / length * thickness * 0.5f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
        glVertex2f(x1 + nx, y1 + ny);
        glVertex2f(x2 + nx, y2 + ny);
        glVertex2f(x2 - nx, y2 - ny);
        glVertex2f(x1 - nx, y1 - ny);
    glEnd();

    glDisable(GL_BLEND);
}

void renderer_get_camera(float* outX, float* outY) {
    if (outX) *outX = g_cameraX;
    if (outY) *outY = g_cameraY;
}

void renderer_draw_rect_screen(float x, float y, float width, float height,
                                float r, float g, float b, float a) {
    renderer_draw_rect(x + g_cameraX, y + g_cameraY, width, height, r, g, b, a);
}

void renderer_draw_circle_screen(float centerX, float centerY, float radius,
                                  float r, float g, float b, float a) {
    renderer_draw_circle(centerX + g_cameraX, centerY + g_cameraY, radius, r, g, b, a);
}

struct Glyph {
    char c;
    const char* rows[7];
};

// clang-format off
static const Glyph FONT[] = {
    { 'A', { "01110", "10001", "10001", "11111", "10001", "10001", "10001" } },
    { 'B', { "11110", "10001", "10001", "11110", "10001", "10001", "11110" } },
    { 'C', { "01110", "10001", "10000", "10000", "10000", "10001", "01110" } },
    { 'D', { "11110", "10001", "10001", "10001", "10001", "10001", "11110" } },
    { 'E', { "11111", "10000", "10000", "11110", "10000", "10000", "11111" } },
    { 'F', { "11111", "10000", "10000", "11110", "10000", "10000", "10000" } },
    { 'G', { "01110", "10001", "10000", "10111", "10001", "10001", "01110" } },
    { 'H', { "10001", "10001", "10001", "11111", "10001", "10001", "10001" } },
    { 'I', { "11111", "00100", "00100", "00100", "00100", "00100", "11111" } },
    { 'J', { "00111", "00010", "00010", "00010", "00010", "10010", "01100" } },
    { 'K', { "10001", "10010", "10100", "11000", "10100", "10010", "10001" } },
    { 'L', { "10000", "10000", "10000", "10000", "10000", "10000", "11111" } },
    { 'M', { "10001", "11011", "10101", "10101", "10001", "10001", "10001" } },
    { 'N', { "10001", "11001", "10101", "10011", "10001", "10001", "10001" } },
    { 'O', { "01110", "10001", "10001", "10001", "10001", "10001", "01110" } },
    { 'P', { "11110", "10001", "10001", "11110", "10000", "10000", "10000" } },
    { 'Q', { "01110", "10001", "10001", "10001", "10101", "10010", "01101" } },
    { 'R', { "11110", "10001", "10001", "11110", "10100", "10010", "10001" } },
    { 'S', { "01111", "10000", "10000", "01110", "00001", "00001", "11110" } },
    { 'T', { "11111", "00100", "00100", "00100", "00100", "00100", "00100" } },
    { 'U', { "10001", "10001", "10001", "10001", "10001", "10001", "01110" } },
    { 'V', { "10001", "10001", "10001", "10001", "10001", "01010", "00100" } },
    { 'W', { "10001", "10001", "10001", "10101", "10101", "10101", "01010" } },
    { 'X', { "10001", "10001", "01010", "00100", "01010", "10001", "10001" } },
    { 'Y', { "10001", "10001", "01010", "00100", "00100", "00100", "00100" } },
    { 'Z', { "11111", "00001", "00010", "00100", "01000", "10000", "11111" } },
    { '0', { "01110", "10001", "10011", "10101", "11001", "10001", "01110" } },
    { '1', { "00100", "01100", "00100", "00100", "00100", "00100", "01110" } },
    { '2', { "01110", "10001", "00001", "00010", "00100", "01000", "11111" } },
    { '3', { "11110", "00001", "00001", "01110", "00001", "00001", "11110" } },
    { '4', { "00010", "00110", "01010", "10010", "11111", "00010", "00010" } },
    { '5', { "11111", "10000", "11110", "00001", "00001", "10001", "01110" } },
    { '6', { "00110", "01000", "10000", "11110", "10001", "10001", "01110" } },
    { '7', { "11111", "00001", "00010", "00100", "01000", "01000", "01000" } },
    { '8', { "01110", "10001", "10001", "01110", "10001", "10001", "01110" } },
    { '9', { "01110", "10001", "10001", "01111", "00001", "00010", "01100" } },
    { ' ', { "00000", "00000", "00000", "00000", "00000", "00000", "00000" } },
    { ':', { "00000", "00100", "00100", "00000", "00100", "00100", "00000" } },
    { '-', { "00000", "00000", "00000", "11111", "00000", "00000", "00000" } },
    { '/', { "00001", "00001", "00010", "00100", "01000", "10000", "10000" } },
    { '!', { "00100", "00100", "00100", "00100", "00100", "00000", "00100" } },
    { '.', { "00000", "00000", "00000", "00000", "00000", "00000", "00100" } },
    { '%', { "11001", "11010", "00010", "00100", "01000", "01011", "10011" } },
    { '+', { "00000", "00100", "00100", "11111", "00100", "00100", "00000" } },
    { '?', { "01110", "10001", "00001", "00010", "00100", "00000", "00100" } },
    { '<', { "00010", "00100", "01000", "10000", "01000", "00100", "00010" } },
    { '>', { "01000", "00100", "00010", "00001", "00010", "00100", "01000" } },
    { ',', { "00000", "00000", "00000", "00000", "00110", "00100", "01000" } },
    { '\'', { "00100", "00100", "01000", "00000", "00000", "00000", "00000" } },
    { '(', { "00010", "00100", "01000", "01000", "01000", "00100", "00010" } },
    { ')', { "01000", "00100", "00010", "00010", "00010", "00100", "01000" } },
};
// clang-format on

static const Glyph* find_glyph(char c) {
    c = (char)std::toupper((unsigned char)c);
    for (const Glyph& glyph : FONT) {
        if (glyph.c == c) return &glyph;
    }
    return nullptr;
}

static void draw_text_raw(const char* text, float x, float y, float scale,
                           float r, float g, float b, float a) {
    float cursorX = x;
    for (const char* p = text; *p != '\0'; p++) {
        const Glyph* glyph = find_glyph(*p);
        if (glyph != nullptr) {
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (glyph->rows[row][col] == '1') {
                        renderer_draw_rect_screen(cursorX + col * scale, y + row * scale,
                                                   scale, scale, r, g, b, a);
                    }
                }
            }
        }
        cursorX += 6.0f * scale;
    }
}

void renderer_draw_text_screen(const char* text, float x, float y, float scale,
                                float r, float g, float b, float a) {
    float shadowOffset = (scale >= 2.0f) ? scale : 1.0f;
    draw_text_raw(text, x + shadowOffset, y + shadowOffset, scale, 0.02f, 0.02f, 0.04f, 0.8f * a);
    draw_text_raw(text, x, y, scale, r, g, b, a);
}

float renderer_text_width(const char* text, float scale) {
    int length = 0;
    for (const char* p = text; *p != '\0'; p++) length++;
    return (float)length * 6.0f * scale;
}

float renderer_text_width_scaled(const char* text, float scaleX) {
    int length = 0;
    for (const char* p = text; *p != '\0'; p++) length++;
    if (length == 0) return 0.0f;
    return ((float)length * 6.0f - 1.0f) * scaleX;
}

// Centered text where width and height scale independently, batched into a
// single quad pass (used for the perspective story crawl).
void renderer_draw_text_perspective(const char* text, float centerX, float y,
                                     float scaleX, float scaleY,
                                     float r, float g, float b, float a) {
    if (a <= 0.0f) return;
    float cursorX = centerX - renderer_text_width_scaled(text, scaleX) * 0.5f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Soft dark drop shadow first, then the glyphs.
    for (int pass = 0; pass < 2; pass++) {
        float offX = pass == 0 ? std::max(1.0f, scaleX * 0.6f) : 0.0f;
        float offY = pass == 0 ? std::max(1.0f, scaleY * 0.6f) : 0.0f;
        if (pass == 0) glColor4f(0.01f, 0.01f, 0.03f, 0.7f * a);
        else glColor4f(r, g, b, a);

        float cx = cursorX;
        glBegin(GL_QUADS);
        for (const char* p = text; *p != '\0'; p++) {
            const Glyph* glyph = find_glyph(*p);
            if (glyph != nullptr) {
                for (int row = 0; row < 7; row++) {
                    for (int col = 0; col < 5; col++) {
                        if (glyph->rows[row][col] == '1') {
                            float x0 = cx + offX + col * scaleX;
                            float y0 = y + offY + row * scaleY;
                            glVertex2f(x0, y0);
                            glVertex2f(x0 + scaleX, y0);
                            glVertex2f(x0 + scaleX, y0 + scaleY);
                            glVertex2f(x0, y0 + scaleY);
                        }
                    }
                }
            }
            cx += 6.0f * scaleX;
        }
        glEnd();
    }

    glDisable(GL_BLEND);
}
