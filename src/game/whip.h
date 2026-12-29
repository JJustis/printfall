#pragma once

struct EnemySystem;
struct ExplosionSystem;

static const float WHIP_COOLDOWN = 0.35f;
static const float WHIP_RANGE = 60.0f;
static const int WHIP_DAMAGE = 20;

// Performs an instant melee swing from (originX, originY) toward (aimX, aimY),
// damaging any enemy within WHIP_RANGE in that direction. Caller is
// responsible for enforcing WHIP_COOLDOWN between calls.
void whip_attack(EnemySystem& enemies, float originX, float originY, float aimX, float aimY,
                 ExplosionSystem* explosions = nullptr);
