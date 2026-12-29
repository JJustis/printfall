#pragma once

#include "../game/input.h"

struct PlatformWindow;

PlatformWindow* platform_create_window(const char* title, int width, int height);
void platform_destroy_window(PlatformWindow* window);

// Pumps OS events. Returns false when the window should close.
bool platform_pump_events(PlatformWindow* window);

void platform_swap_buffers(PlatformWindow* window);

void platform_get_window_size(PlatformWindow* window, int* outWidth, int* outHeight);

const InputState& platform_get_input(PlatformWindow* window);

double platform_get_time_seconds();
