#pragma once

#include <vector>

#include "player.h"

// A respawn terminal mounted on a stable (normal) platform. Touching it makes
// it the active respawn point; subsequent deaths return the player there.
struct Checkpoint {
    float x, y;              // terminal sprite top-left in world space
    float width, height;     // terminal bounds in world pixels
    float respawnX, respawnY; // player top-left position on respawn
    bool active;
    float activateFlash;     // >0 right after activation (burst feedback)
};

struct CheckpointSystem {
    std::vector<Checkpoint> checkpoints;
};

CheckpointSystem checkpoint_system_create();

// Places a terminal on top of the given platform (terminal sits with its base
// on the platform surface, at a random horizontal spot with a margin).
Checkpoint& checkpoint_system_add(CheckpointSystem& system, float platformX, float platformY,
                                   float platformWidth, float terminalWidth, float terminalHeight,
                                   float playerWidth, float playerHeight);

// Advances activation feedback timers and activates a terminal when the player
// touches it (deactivating any previously active one).
// Returns true on the frame a checkpoint becomes active.
bool checkpoint_system_update(CheckpointSystem& system, const Player& player, float deltaTime);

// Returns the currently active checkpoint, or nullptr if none is active.
const Checkpoint* checkpoint_system_active(const CheckpointSystem& system);
