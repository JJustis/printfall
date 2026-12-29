#pragma once

void renderer_begin_frame(int windowWidth, int windowHeight, float cameraX, float cameraY);

void renderer_draw_rect(float x, float y, float width, float height,
                         float r, float g, float b, float a = 1.0f);

void renderer_draw_circle(float centerX, float centerY, float radius,
                           float r, float g, float b, float a = 1.0f);

void renderer_draw_triangle(float x1, float y1, float x2, float y2, float x3, float y3,
                             float r, float g, float b, float a = 1.0f);

void renderer_draw_line(float x1, float y1, float x2, float y2, float thickness,
                         float r, float g, float b, float a = 1.0f);

void renderer_get_camera(float* outX, float* outY);

// Screen-space helpers: coordinates ignore the camera and are relative to the
// window's top-left corner. Used for the HUD.
void renderer_draw_rect_screen(float x, float y, float width, float height,
                                float r, float g, float b, float a = 1.0f);

void renderer_draw_circle_screen(float centerX, float centerY, float radius,
                                  float r, float g, float b, float a = 1.0f);

void renderer_draw_text_screen(const char* text, float x, float y, float scale,
                                float r, float g, float b, float a = 1.0f);

float renderer_text_width(const char* text, float scale);
float renderer_text_width_scaled(const char* text, float scaleX);

// Centered text with independent horizontal/vertical scaling, drawn in one
// batched pass (used for the perspective story crawl on the intro screen).
void renderer_draw_text_perspective(const char* text, float centerX, float y,
                                     float scaleX, float scaleY,
                                     float r, float g, float b, float a);
