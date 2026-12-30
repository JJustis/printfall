#pragma once

// Ending sequence drawn over the frozen arena once the final boss falls:
// a bright victory flash, celebration bursts, a title card, then a scrolling
// credits crawl flying through a warp-speed starfield.  timeSeconds counts up
// from the moment the victory phase begins.  Covers the whole window.
void ending_draw(float timeSeconds, int windowWidth, int windowHeight);
