#include "player.h"
#include "audio.h"

#include <cmath>

static const float MAX_MOVE_SPEED = 300.0f;    // pixels per second
static const float ACCELERATION = 2200.0f;     // pixels per second^2
static const float FRICTION = 2600.0f;         // pixels per second^2 (ground, no input)
static const float AIR_FRICTION = 900.0f;      // pixels per second^2 (air, no input)
static const float ICE_ACCELERATION = 750.0f;  // pixels per second^2 (slick footing)
static const float ICE_FRICTION = 170.0f;      // pixels per second^2 (ice, no input)
static const float SPEED_SHED = 1500.0f;       // pixels per second^2, bleed off boost speed after leaving a pad

static const float GRAVITY = 1400.0f;          // pixels per second^2
static const float JUMP_VELOCITY = -550.0f;    // pixels per second (negative = up)
static const float JUMP_CUT_MULTIPLIER = 0.45f; // applied to upward velocity on early release
static const float MAX_FALL_SPEED = 1000.0f;

static const float COYOTE_TIME = 0.1f;         // seconds after leaving ground jump still works
static const float JUMP_BUFFER_TIME = 0.12f;   // seconds a jump press is remembered before landing

static const float WALL_SLIDE_MAX_FALL_SPEED = 150.0f;
static const float WALL_KICK_VELOCITY_X = 420.0f;
static const float WALL_KICK_VELOCITY_Y = -550.0f;
static const float WALL_PROBE_DISTANCE = 2.0f; // how far past the player's edge to check for a wall

Player player_create(float x, float y) {
    Player player = {};
    player.x = x;
    player.y = y;
    player.width = 28.0f;
    player.height = 32.0f;
    player.velocityX = 0.0f;
    player.velocityY = 0.0f;
    player.onGround = false;
    player.timeSinceGrounded = COYOTE_TIME + 1.0f;
    player.jumpBufferTimer = 0.0f;
    player.facingLeft = false;
    player.animTime = 0.0f;
    player.touchingWallLeft = false;
    player.touchingWallRight = false;
    player.isWallSliding = false;
    player.hasDoubleJumpAvailable = true;
    player.isRolling = false;
    player.rollTimer = 0.0f;
    player.isInvulnerable = false;
    player.isLedgeGrabbing = false;
    player.groundIsIce = false;
    player.groundSpeedMult = 1.0f;
    player.ledgeGrabX = 0.0f;
    player.ledgeGrabY = 0.0f;
    return player;
}

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

static void resolve_horizontal_collisions(Player& player, Platform* platforms, int platformCount) {
    for (int i = 0; i < platformCount; i++) {
        Platform& plat = platforms[i];
        if (!plat.isSolid()) continue;
        if (!aabb_overlap(player.x, player.y, player.width, player.height,
                           plat.x, plat.y, plat.width, plat.height)) {
            continue;
        }

        if (player.velocityX > 0.0f) {
            player.x = plat.x - player.width;
        } else if (player.velocityX < 0.0f) {
            player.x = plat.x + plat.width;
        }
        player.velocityX = 0.0f;
    }
}

static void resolve_vertical_collisions(Player& player, Platform* platforms, int platformCount,
                                          bool& landedThisFrame, Platform*& landedPlatform) {
    landedThisFrame = false;
    landedPlatform = nullptr;

    for (int i = 0; i < platformCount; i++) {
        Platform& plat = platforms[i];
        if (!plat.isSolid()) continue;
        if (!aabb_overlap(player.x, player.y, player.width, player.height,
                           plat.x, plat.y, plat.width, plat.height)) {
            continue;
        }

        if (player.velocityY > 0.0f) {
            player.y = plat.y - player.height;
            landedThisFrame = true;
            landedPlatform = &plat;

            if (plat.type == PlatformType::Bouncy) {
                player.velocityY = BOUNCE_VELOCITY_Y;
                landedThisFrame = false; // bounced, not a normal landing
            } else {
                player.velocityY = 0.0f;
            }
        } else if (player.velocityY < 0.0f) {
            player.y = plat.y + plat.height;
            player.velocityY = 0.0f;
        }
    }
}

static void detect_walls(Player& player, const Platform* platforms, int platformCount) {
    player.touchingWallLeft = false;
    player.touchingWallRight = false;

    for (int i = 0; i < platformCount; i++) {
        const Platform& plat = platforms[i];
        if (!plat.isSolid()) continue;

        // Probe a thin strip just to the left of the player.
        if (aabb_overlap(player.x - WALL_PROBE_DISTANCE, player.y, WALL_PROBE_DISTANCE, player.height,
                          plat.x, plat.y, plat.width, plat.height)) {
            player.touchingWallLeft = true;
        }

        // Probe a thin strip just to the right of the player.
        if (aabb_overlap(player.x + player.width, player.y, WALL_PROBE_DISTANCE, player.height,
                          plat.x, plat.y, plat.width, plat.height)) {
            player.touchingWallRight = true;
        }
    }
}

static void check_hazard_contact(Player& player, const Platform* platforms, int platformCount) {
    player.tookHazardDamageThisFrame = false;

    for (int i = 0; i < platformCount; i++) {
        const Platform& plat = platforms[i];
        if (!plat.damagesOnTouch()) continue;
        if (plat.broken) continue;

        if (aabb_overlap(player.x, player.y, player.width, player.height,
                          plat.x, plat.y, plat.width, plat.height)) {
            player.tookHazardDamageThisFrame = true;
        }
    }
}

// Looks for a ledge the player can grab: a wall is touched, and just above
// the player's head there is empty space while a platform's top surface
// sits right at that height on the touched side (i.e. a climbable corner).
static bool try_find_ledge(Player& player, const Platform* platforms, int platformCount,
                            float& outLedgeX, float& outLedgeY) {
    if (!player.touchingWallLeft && !player.touchingWallRight) return false;

    float probeX = player.touchingWallLeft ? player.x - LEDGE_GRAB_PROBE : player.x + player.width;
    float headY = player.y;

    for (int i = 0; i < platformCount; i++) {
        const Platform& plat = platforms[i];
        if (!plat.isSolid()) continue;

        // The ledge's top surface must be close to the player's head height,
        // and there must be nothing solid covering the space just above it
        // (so the player actually has room to stand once pulled up).
        bool topNearHead = std::fabs(plat.y - headY) < player.height * 0.6f;
        bool xAligned = probeX >= plat.x - LEDGE_GRAB_PROBE && probeX <= plat.x + plat.width + LEDGE_GRAB_PROBE;

        if (topNearHead && xAligned) {
            outLedgeX = player.touchingWallLeft ? plat.x + plat.width : plat.x - player.width;
            outLedgeY = plat.y - player.height;
            return true;
        }
    }
    return false;
}

static void apply_horizontal_movement(Player& player, const InputState& input, float deltaTime) {
    float inputDirection = 0.0f;
    if (input.moveLeft) inputDirection -= 1.0f;
    if (input.moveRight) inputDirection += 1.0f;

    float mult = player.groundSpeedMult > 0.0f ? player.groundSpeedMult : 1.0f;
    float acceleration = ((player.onGround && player.groundIsIce) ? ICE_ACCELERATION : ACCELERATION) * mult;
    if (inputDirection != 0.0f) {
        float maxSpeed = MAX_MOVE_SPEED * mult;
        // Above the cap (e.g. just ran off a speed pad) bleed speed off quickly
        // instead of snapping back to the normal run speed.
        if (player.velocityX > maxSpeed) {
            player.velocityX -= SPEED_SHED * deltaTime;
            if (player.velocityX < maxSpeed) player.velocityX = maxSpeed;
        } else if (player.velocityX < -maxSpeed) {
            player.velocityX += SPEED_SHED * deltaTime;
            if (player.velocityX > -maxSpeed) player.velocityX = -maxSpeed;
        } else {
            player.velocityX += inputDirection * acceleration * deltaTime;
            if (player.velocityX > maxSpeed) player.velocityX = maxSpeed;
            if (player.velocityX < -maxSpeed) player.velocityX = -maxSpeed;
        }
    } else {
        float friction = player.onGround ? (player.groundIsIce ? ICE_FRICTION : FRICTION) : AIR_FRICTION;
        float decelerate = friction * deltaTime;
        if (std::fabs(player.velocityX) <= decelerate) {
            player.velocityX = 0.0f;
        } else {
            player.velocityX -= decelerate * (player.velocityX > 0.0f ? 1.0f : -1.0f);
        }
    }
}

// Balance platforms tip toward whichever side the player stands on and level
// out again when unloaded. Returns the plank currently underfoot, or nullptr.
static Platform* update_balance_platforms(const Player& player, Platform* platforms, int platformCount,
                                           float deltaTime) {
    Platform* under = nullptr;
    float feetY = player.y + player.height;
    float centerX = player.x + player.width * 0.5f;
    for (int i = 0; i < platformCount; i++) {
        Platform& plat = platforms[i];
        if (plat.type != PlatformType::Balance || !plat.isSolid()) continue;
        bool standing = player.onGround &&
                        feetY >= plat.y - 3.0f && feetY <= plat.y + 6.0f &&
                        centerX >= plat.x && centerX <= plat.x + plat.width;
        if (standing) {
            under = &plat;
            float halfW = plat.width * 0.5f;
            float u = (centerX - (plat.x + halfW)) / halfW;
            if (u > 1.0f) u = 1.0f;
            if (u < -1.0f) u = -1.0f;
            // Dead zone near the middle so the plank can be balanced.
            float target = (std::fabs(u) > 0.08f) ? u : 0.0f;
            float rate = BALANCE_TILT_SPEED;
            if (target == 0.0f) rate = BALANCE_RETURN_SPEED;
            float delta = target - plat.tilt;
            float step = rate * deltaTime;
            if (std::fabs(delta) <= step) plat.tilt = target;
            else plat.tilt += (delta > 0.0f ? step : -step);
        } else {
            float step = BALANCE_RETURN_SPEED * deltaTime;
            if (std::fabs(plat.tilt) <= step) plat.tilt = 0.0f;
            else plat.tilt -= (plat.tilt > 0.0f ? step : -step);
        }
    }
    return under;
}

// Speed of a tractor belt currently under the player's feet, or 0.
static float tractor_speed_under_player(const Player& player, const Platform* platforms, int platformCount) {
    float feetY = player.y + player.height;
    for (int i = 0; i < platformCount; i++) {
        const Platform& plat = platforms[i];
        if (plat.type != PlatformType::Tractor || !plat.isSolid()) continue;
        if (player.x + player.width <= plat.x || player.x >= plat.x + plat.width) continue;
        if (std::fabs(feetY - plat.y) <= 3.0f) return plat.tractorSpeed;
    }
    return 0.0f;
}

void platform_system_update(Platform* platforms, int platformCount, float deltaTime) {
    for (int i = 0; i < platformCount; i++) {
        Platform& plat = platforms[i];

        if (plat.type == PlatformType::Popup) {
            plat.popTimer += deltaTime;
            if (plat.popTimer >= POPUP_CYCLE) plat.popTimer -= POPUP_CYCLE;
        }

        if (plat.type == PlatformType::Moving) {
            plat.x += plat.moveVelocityX * deltaTime;
            if (plat.x < plat.moveMinX) {
                plat.x = plat.moveMinX;
                plat.moveVelocityX = std::fabs(plat.moveVelocityX);
            } else if (plat.x + plat.width > plat.moveMaxX) {
                plat.x = plat.moveMaxX - plat.width;
                plat.moveVelocityX = -std::fabs(plat.moveVelocityX);
            }
        }

        if (plat.type == PlatformType::Breakable) {
            if (plat.breakTimer >= 0.0f && !plat.broken) {
                plat.breakTimer -= deltaTime;
                if (plat.breakTimer <= 0.0f) {
                    plat.broken = true;
                    plat.respawnTimer = BREAKABLE_RESPAWN_TIME;
                }
            } else if (plat.broken) {
                plat.respawnTimer -= deltaTime;
                if (plat.respawnTimer <= 0.0f) {
                    plat.broken = false;
                    plat.breakTimer = -1.0f;
                    plat.respawnTimer = -1.0f;
                }
            }
        }
    }
}

void player_update(Player& player, const InputState& input,
                    Platform* platforms, int platformCount, float deltaTime,
                    float screenWidth) {
    // See-saw planks tip under the player's weight and level out otherwise.
    Platform* balance = update_balance_platforms(player, platforms, platformCount, deltaTime);

    // Ledge grab: while hanging, suspend normal physics until the player
    // climbs up (jump) or lets go (moving away from the wall).
    if (player.isLedgeGrabbing) {
        player.velocityX = 0.0f;
        player.velocityY = 0.0f;

        bool letGo = (player.touchingWallLeft && input.moveRight) ||
                     (player.touchingWallRight && input.moveLeft);

        if (input.jumpPressed) {
            // Climb up onto the ledge.
            player.x = player.ledgeGrabX;
            player.y = player.ledgeGrabY;
            player.isLedgeGrabbing = false;
            player.onGround = true;
            player.timeSinceGrounded = 0.0f;
            player.hasDoubleJumpAvailable = true;
            audio_play(Sfx::Jump, 0.8f);
        } else if (letGo) {
            player.isLedgeGrabbing = false;
        } else {
            player.animTime += deltaTime;
            return; // frozen in place while hanging; skip all other physics
        }
    }

    // Roll: a quick ground dash with brief invulnerability, overriding
    // normal horizontal movement for its duration.
    if (input.rollPressed && player.onGround && !player.isRolling) {
        player.isRolling = true;
        player.rollTimer = ROLL_DURATION;
        player.isInvulnerable = true;
        player.velocityX = player.facingLeft ? -ROLL_SPEED : ROLL_SPEED;
    }

    if (player.isRolling) {
        player.rollTimer -= deltaTime;
        if (player.rollTimer <= 0.0f) {
            player.isRolling = false;
            player.isInvulnerable = false;
        }
    }

    if (!player.isRolling) {
        apply_horizontal_movement(player, input, deltaTime);
    }

    // Jump buffering: remember a jump press briefly so it still registers
    // if the player presses jump just before landing or kicking off a wall.
    if (input.jumpPressed) {
        player.jumpBufferTimer = JUMP_BUFFER_TIME;
    } else {
        player.jumpBufferTimer -= deltaTime;
        if (player.jumpBufferTimer < 0.0f) player.jumpBufferTimer = 0.0f;
    }

    // Wall slide: only while airborne, pressed into a wall, and falling.
    player.isWallSliding = !player.onGround && player.velocityY > 0.0f &&
                            ((player.touchingWallLeft && input.moveLeft) ||
                             (player.touchingWallRight && input.moveRight));

    if (player.isWallSliding && player.velocityY > WALL_SLIDE_MAX_FALL_SPEED) {
        player.velocityY = WALL_SLIDE_MAX_FALL_SPEED;
    }

    // Ledge grab: while airborne and falling (or sliding) against a wall,
    // check whether there's a climbable ledge corner right at head height.
    if (!player.onGround && player.velocityY >= 0.0f) {
        float ledgeX, ledgeY;
        if (try_find_ledge(player, platforms, platformCount, ledgeX, ledgeY)) {
            player.isLedgeGrabbing = true;
            player.ledgeGrabX = ledgeX;
            player.ledgeGrabY = ledgeY;
            player.velocityX = 0.0f;
            player.velocityY = 0.0f;
            player.isWallSliding = false;
        }
    }

    // Coyote time: allow jumping briefly after walking off a ledge.
    bool canGroundJump = player.onGround || player.timeSinceGrounded < COYOTE_TIME;

    if (player.jumpBufferTimer > 0.0f) {
        if (player.isWallSliding) {
            // Wall-kick: launch away from the wall, opposite the side touched.
            player.velocityX = player.touchingWallLeft ? WALL_KICK_VELOCITY_X : -WALL_KICK_VELOCITY_X;
            player.velocityY = WALL_KICK_VELOCITY_Y;
            player.jumpBufferTimer = 0.0f;
            player.onGround = false;
            player.timeSinceGrounded = COYOTE_TIME + 1.0f;
            audio_play(Sfx::WallKick);
        } else if (canGroundJump) {
            player.velocityY = JUMP_VELOCITY;
            player.jumpBufferTimer = 0.0f;
            player.timeSinceGrounded = COYOTE_TIME + 1.0f;
            player.onGround = false;
            audio_play(Sfx::Jump);
        } else if (player.hasDoubleJumpAvailable) {
            player.velocityY = JUMP_VELOCITY;
            player.jumpBufferTimer = 0.0f;
            player.hasDoubleJumpAvailable = false;
            audio_play(Sfx::Jump, 0.85f);
        }
    }

    // Variable jump height: cut the jump short if the button is released
    // while still moving upward.
    if (!input.jump && player.velocityY < 0.0f) {
        player.velocityY *= JUMP_CUT_MULTIPLIER;
    }

    player.velocityY += GRAVITY * deltaTime;
    if (player.velocityY > MAX_FALL_SPEED) {
        player.velocityY = MAX_FALL_SPEED;
    }

    // Tractor belts drag whoever stands on them along before the player's own
    // motion is resolved, so walking with or against the belt still works.
    if (player.onGround) {
        float beltSpeed = tractor_speed_under_player(player, platforms, platformCount);
        if (beltSpeed != 0.0f) player.x += beltSpeed * deltaTime;
        // Once a balance plank is tipped past its balance point, the slope
        // drags the player down toward the low end.
        if (balance && std::fabs(balance->tilt) > 0.30f) {
            float tip = std::fabs(balance->tilt);
            float over = (tip - 0.30f) / 0.70f;
            player.x += balance->tilt * BALANCE_SLIDE_SPEED * over * deltaTime;
        }
    }

    // Move and resolve one axis at a time to keep collision simple and stable.
    player.x += player.velocityX * deltaTime;

    if (player.x + player.width < 0.0f) {
        player.x = screenWidth;
    } else if (player.x > screenWidth) {
        player.x = -player.width;
    }

    resolve_horizontal_collisions(player, platforms, platformCount);

    player.y += player.velocityY * deltaTime;
    bool landedThisFrame;
    Platform* landedPlatform;
    resolve_vertical_collisions(player, platforms, platformCount, landedThisFrame, landedPlatform);

    if (landedThisFrame) {
        player.onGround = true;
        player.timeSinceGrounded = 0.0f;
        player.hasDoubleJumpAvailable = true;

        if (landedPlatform->type == PlatformType::Breakable && landedPlatform->breakTimer < 0.0f) {
            landedPlatform->breakTimer = BREAKABLE_FUSE_TIME;
        }
        if (landedPlatform->type == PlatformType::Moving) {
            // Ride along with the moving platform's horizontal motion.
            player.x += landedPlatform->moveVelocityX * deltaTime;
        }
        player.groundIsIce = (landedPlatform->type == PlatformType::Ice);
        player.groundSpeedMult = (landedPlatform->type == PlatformType::Boost) ? BOOST_SPEED_MULT : 1.0f;
    } else {
        player.onGround = false;
        player.groundIsIce = false;
        player.groundSpeedMult = 1.0f;
        player.timeSinceGrounded += deltaTime;
    }

    check_hazard_contact(player, platforms, platformCount);

    detect_walls(player, platforms, platformCount);

    if (player.touchingWallLeft || player.touchingWallRight) {
        player.hasDoubleJumpAvailable = true;
    }

    if (player.isWallSliding) {
        // Face toward the wall being slid on.
        player.facingLeft = player.touchingWallLeft;
    } else if (player.velocityX > 1.0f) {
        player.facingLeft = false;
    } else if (player.velocityX < -1.0f) {
        player.facingLeft = true;
    }

    player.animTime += deltaTime;
}
