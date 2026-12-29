#include "checkpoint.h"

#include <cstdlib>

static float cp_clamp(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

CheckpointSystem checkpoint_system_create() {
    CheckpointSystem system;
    return system;
}

Checkpoint& checkpoint_system_add(CheckpointSystem& system, float platformX, float platformY,
                                   float platformWidth, float terminalWidth, float terminalHeight,
                                   float playerWidth, float playerHeight) {
    Checkpoint cp;
    const float margin = 18.0f;
    float range = platformWidth - terminalWidth - margin * 2.0f;
    float offset = margin;
    if (range > 1.0f) {
        offset += (float)(rand() % (int)range);
    } else {
        offset = (platformWidth - terminalWidth) * 0.5f;
        if (offset < 0.0f) offset = 0.0f;
    }

    cp.x = platformX + offset;
    cp.y = platformY - terminalHeight;
    cp.width = terminalWidth;
    cp.height = terminalHeight;
    cp.respawnX = cp_clamp(cp.x + terminalWidth * 0.5f - playerWidth * 0.5f,
                           platformX + 4.0f, platformX + platformWidth - playerWidth - 4.0f);
    cp.respawnY = platformY - playerHeight;
    cp.active = false;
    cp.activateFlash = 0.0f;

    system.checkpoints.push_back(cp);
    return system.checkpoints.back();
}

bool checkpoint_system_update(CheckpointSystem& system, const Player& player, float deltaTime) {
    bool newlyActivated = false;

    for (Checkpoint& cp : system.checkpoints) {
        if (cp.activateFlash > 0.0f) {
            cp.activateFlash -= deltaTime;
            if (cp.activateFlash < 0.0f) cp.activateFlash = 0.0f;
        }
    }

    // Pick up the first terminal the player is touching.
    Checkpoint* touched = nullptr;
    for (Checkpoint& cp : system.checkpoints) {
        if (cp.active) continue;
        bool overlapX = player.x < cp.x + cp.width + 4.0f && player.x + player.width > cp.x - 4.0f;
        bool overlapY = player.y < cp.y + cp.height && player.y + player.height > cp.y - 4.0f;
        if (overlapX && overlapY) {
            touched = &cp;
            break;
        }
    }

    if (touched) {
        for (Checkpoint& cp : system.checkpoints) {
            cp.active = false;
        }
        touched->active = true;
        touched->activateFlash = 0.3f;
        newlyActivated = true;
    }

    return newlyActivated;
}

const Checkpoint* checkpoint_system_active(const CheckpointSystem& system) {
    for (const Checkpoint& cp : system.checkpoints) {
        if (cp.active) return &cp;
    }
    return nullptr;
}
