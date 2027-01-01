#pragma once

struct InputState {
    bool moveLeft;
    bool moveRight;
    bool jump;          // Space key, held state
    bool jumpPressed;   // true only on the frame Space was first pressed (for double jump detection)
    bool firePressed;   // true only on the frame left mouse button was first clicked
    bool fireHeld;      // true while the left mouse button is held down
    bool weaponCyclePressed; // true only on the frame E was first pressed
    bool upgradeCyclePressed; // true only on the frame Q was first pressed
    bool abilityPressed; // true only on the frame G was first pressed (use stored ability)
    bool rollPressed;    // true only on the frame Shift was first pressed
    bool pausePressed;   // true only on the frame P or Escape was first pressed
    bool restartPressed; // true only on the frame R was first pressed
    int numberPressed;   // 1..4 when a number key was first pressed this frame, otherwise 0
    float mouseX, mouseY; // mouse position in window pixel coordinates
};
