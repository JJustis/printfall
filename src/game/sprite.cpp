#include "sprite.h"
#include "renderer.h"

#include <GL/gl.h>
#include <cmath>

SpriteTexture sprite_upload(const SpriteFrame& frame) {
    SpriteTexture texture;
    texture.width = frame.width;
    texture.height = frame.height;

    glGenTextures(1, &texture.glTextureId);
    glBindTexture(GL_TEXTURE_2D, texture.glTextureId);

    // Nearest filtering keeps hard pixel edges instead of blurring them.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, frame.width, frame.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, frame.pixels);

    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

void sprite_draw(const SpriteTexture& texture, float x, float y, float scale, bool flipHorizontal) {
    float drawWidth = texture.width * scale;
    float drawHeight = texture.height * scale;

    float u0 = flipHorizontal ? 1.0f : 0.0f;
    float u1 = flipHorizontal ? 0.0f : 1.0f;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindTexture(GL_TEXTURE_2D, texture.glTextureId);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
        glTexCoord2f(u0, 0.0f); glVertex2f(x, y);
        glTexCoord2f(u1, 0.0f); glVertex2f(x + drawWidth, y);
        glTexCoord2f(u1, 1.0f); glVertex2f(x + drawWidth, y + drawHeight);
        glTexCoord2f(u0, 1.0f); glVertex2f(x, y + drawHeight);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

void sprite_draw_rotated(const SpriteTexture& texture, float centerX, float centerY, float scale,
                          float angle, bool flipHorizontal) {
    float halfW = texture.width * scale * 0.5f;
    float halfH = texture.height * scale * 0.5f;

    float u0 = flipHorizontal ? 1.0f : 0.0f;
    float u1 = flipHorizontal ? 0.0f : 1.0f;

    float c = std::cos(angle);
    float s = std::sin(angle);

    float lx[4] = { -halfW,  halfW, halfW, -halfW };
    float ly[4] = { -halfH, -halfH, halfH,  halfH };
    float uu[4] = { u0, u1, u1, u0 };
    float vv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, texture.glTextureId);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++) {
        float x = centerX + lx[i] * c - ly[i] * s;
        float y = centerY + lx[i] * s + ly[i] * c;
        glTexCoord2f(uu[i], vv[i]);
        glVertex2f(x, y);
    }
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

void sprite_draw_screen(const SpriteTexture& texture, float x, float y, float scale,
                         bool flipHorizontal) {
    float cameraX, cameraY;
    renderer_get_camera(&cameraX, &cameraY);
    sprite_draw(texture, x + cameraX, y + cameraY, scale, flipHorizontal);
}

void sprite_draw_partial_vertical(const SpriteTexture& texture, float x, float y, float scale,
                                   float visibleFraction, bool flipHorizontal) {
    if (visibleFraction <= 0.0f) return;
    if (visibleFraction > 1.0f) visibleFraction = 1.0f;

    float fullDrawWidth = texture.width * scale;
    float visibleDrawHeight = texture.height * scale * visibleFraction;

    float u0 = flipHorizontal ? 1.0f : 0.0f;
    float u1 = flipHorizontal ? 0.0f : 1.0f;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindTexture(GL_TEXTURE_2D, texture.glTextureId);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
        glTexCoord2f(u0, 0.0f);              glVertex2f(x, y);
        glTexCoord2f(u1, 0.0f);              glVertex2f(x + fullDrawWidth, y);
        glTexCoord2f(u1, visibleFraction);   glVertex2f(x + fullDrawWidth, y + visibleDrawHeight);
        glTexCoord2f(u0, visibleFraction);   glVertex2f(x, y + visibleDrawHeight);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}
