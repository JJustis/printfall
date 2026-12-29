#pragma once

// A sprite is a small grid of pixels, each either transparent or an RGB color.
// Defined as hand-written pixel art directly in code (no file loading).

struct Pixel {
    unsigned char r, g, b, a; // a = 0 means transparent
};

struct SpriteFrame {
    const Pixel* pixels; // row-major, width * height
    int width;
    int height;
};

// GPU handle for an uploaded frame, with nearest-neighbor filtering so
// pixel art stays crisp when scaled up.
struct SpriteTexture {
    unsigned int glTextureId;
    int width;
    int height;
};

SpriteTexture sprite_upload(const SpriteFrame& frame);
void sprite_draw(const SpriteTexture& texture, float x, float y, float scale, bool flipHorizontal = false);

// Draws a sprite centered at (centerX, centerY), rotated by angle (radians,
// positive = clockwise in screen space). Used for the airborne front flip.
void sprite_draw_rotated(const SpriteTexture& texture, float centerX, float centerY, float scale,
                          float angle, bool flipHorizontal = false);

// Draws at window coordinates, ignoring the camera translation (used for HUD
// icons and overlay art).
void sprite_draw_screen(const SpriteTexture& texture, float x, float y, float scale,
                         bool flipHorizontal = false);

// Draws only the top `visibleFraction` (0..1) of the texture's height,
// leaving the rest undrawn. Used for the printer's row-by-row reveal
// without needing to re-upload a new texture every frame.
void sprite_draw_partial_vertical(const SpriteTexture& texture, float x, float y, float scale,
                                   float visibleFraction, bool flipHorizontal = false);
