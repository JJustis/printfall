#pragma once

#include <cmath>

#include "input.h"

struct Player {
    float x, y;
    float width, height;
    float velocityX, velocityY;
    bool onGround;
    float timeSinceGrounded;  // for coyote time
    float jumpBufferTimer;    // for jump buffering
    bool facingLeft;
    float animTime;
    bool touchingWallLeft;
    bool touchingWallRight;
    bool isWallSliding;
    bool hasDoubleJumpAvailable;
    bool tookHazardDamageThisFrame; // set when standing on/touching a damaging platform
    bool groundIsIce;     // standing on an icy platform (slippery movement)
    float groundSpeedMult; // run-speed multiplier from the platform underfoot (1 normally)

    bool isRolling;
    float rollTimer;      // counts down while rolling
    bool isInvulnerable;  // true while rolling (brief i-frames)

    bool isLedgeGrabbing;
    float ledgeGrabX, ledgeGrabY; // world position of the grabbed ledge corner
};

enum class PlatformType {
    Normal,
    Bouncy,     // launches the player upward on contact
    Breakable,  // starts crumbling once stepped on, then disappears
    Moving,     // slides back and forth horizontally, carries the player
    Popup,      // retractable: pushes into its slot, then pops back out
    Spikes,     // solid-ish but damages the player on contact
    Tractor,    // belt that drags the player and foes along in one direction
    Ice,        // slick platform: low friction, slippery footing
    Boost,      // speed pad: standing on it boosts running speed and acceleration
    Balance,    // seesaw plank: tips toward the side the player stands on and slides them off
};

// Pop-in / pop-out (retractable) platform timing. A popup platform starts
// fully extended, then loops: extended -> pushes into its slot -> hidden
// (only the glowing slot remains) -> pops back out with a springy overshoot.
static const float POPUP_OUT_HOLD = 2.5f;   // seconds fully extended
static const float POPUP_PUSH_TIME = 0.30f; // seconds to push back in
static const float POPUP_IN_HOLD = 1.15f;   // seconds hidden in the slot
static const float POPUP_POP_TIME = 0.34f;  // seconds to pop back out
static const float POPUP_CYCLE = POPUP_OUT_HOLD + POPUP_PUSH_TIME + POPUP_IN_HOLD + POPUP_POP_TIME;
static const float POPUP_SOLID_REVEAL = 0.85f;

struct Platform {
    float x, y;
    float width, height;
    PlatformType type = PlatformType::Normal;

    // Moving platforms.
    float moveMinX = 0.0f, moveMaxX = 0.0f;
    float moveVelocityX = 0.0f;

    // Tractor (conveyor) platforms: constant push in px/s (+right, -left).
    float tractorSpeed = 0.0f;

    // Balance (seesaw) platforms: -1 = fully tipped left, +1 = fully tipped right.
    float tilt = 0.0f;

    // Breakable platforms.
    float breakTimer = -1.0f;   // -1 = not yet triggered, counts down once stepped on
    bool broken = false;        // once true, acts as if it doesn't exist
    float respawnTimer = -1.0f; // -1 = not pending respawn, counts down while broken

    // Pop-in / pop-out platforms (seconds into the extend/retract cycle).
    float popTimer = 0.0f;

    // 0 = pushed in (slot only), 1 = fully popped out, >1 = springy overshoot.
    float popupReveal() const {
        float t = std::fmod(popTimer, POPUP_CYCLE);
        if (t < 0.0f) t += POPUP_CYCLE;
        if (t < POPUP_OUT_HOLD) return 1.0f;
        t -= POPUP_OUT_HOLD;
        if (t < POPUP_PUSH_TIME) {
            float u = t / POPUP_PUSH_TIME;
            u = u * u * (3.0f - 2.0f * u); // smoothstep
            return 1.0f - u;
        }
        t -= POPUP_PUSH_TIME;
        if (t < POPUP_IN_HOLD) return 0.0f;
        t -= POPUP_IN_HOLD;
        float u = t / POPUP_POP_TIME;
        if (u > 1.0f) u = 1.0f;
        float inv = u - 1.0f;
        return 1.0f + 2.70158f * inv * inv * inv + 1.70158f * inv * inv; // ease-out-back
    }

    // True just before it pops back out, so the slot can flash a warning.
    bool popupWarn() const {
        float t = std::fmod(popTimer, POPUP_CYCLE);
        if (t < 0.0f) t += POPUP_CYCLE;
        float inStart = POPUP_OUT_HOLD + POPUP_PUSH_TIME;
        return t > inStart + POPUP_IN_HOLD - 0.45f && t < inStart + POPUP_IN_HOLD;
    }

    bool damagesOnTouch() const {
        return type == PlatformType::Spikes;
    }

    bool isSolid() const {
        if (broken) return false;
        if (type == PlatformType::Popup) return popupReveal() >= POPUP_SOLID_REVEAL;
        return true;
    }
};

static const float BREAKABLE_FUSE_TIME = 0.4f;   // seconds standing on it before it breaks
static const float BREAKABLE_RESPAWN_TIME = 3.0f; // seconds broken before it reappears
static const float BOUNCE_VELOCITY_Y = -850.0f; // pixels per second, stronger than a normal jump
static const float BOOST_SPEED_MULT = 1.65f;    // speed pads multiply max run speed and acceleration
static const float BALANCE_TILT_SPEED = 1.5f;    // per second, tilt toward the weighted side
static const float BALANCE_RETURN_SPEED = 2.4f;  // per second, level out when unloaded
static const float BALANCE_SLIDE_SPEED = 190.0f; // px/s downhill slide at full tip
static const float BALANCE_MAX_DROP = 8.0f;      // visual drop of the low end when fully tipped

static const float ROLL_DURATION = 0.25f;   // seconds
static const float ROLL_SPEED = 600.0f;     // pixels per second, overrides normal move speed
static const float LEDGE_GRAB_PROBE = 4.0f; // how far past the player's edge to check for a ledge

Player player_create(float x, float y);

void player_update(Player& player, const InputState& input,
                    Platform* platforms, int platformCount, float deltaTime,
                    float screenWidth);

// Moves moving platforms and advances breakable platform fuses; call once
// per frame before player_update so collisions see up-to-date positions.
void platform_system_update(Platform* platforms, int platformCount, float deltaTime);
