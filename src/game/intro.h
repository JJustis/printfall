#pragma once

#include "sprite.h"
#include "printer_sprite.h"

struct PlatformWindow;

// Plays the opening cinematic: a Star-Wars-style story crawl over a 3D
// starfield flight, ending with the space printer flying in, printing the
// starting scaffold platform, and handing off to gameplay.
// Returns false if the window was closed during the intro.
bool intro_play(PlatformWindow* window, const PrinterSpriteSet& printerSprites,
                const SpriteTexture& tileTexture);
