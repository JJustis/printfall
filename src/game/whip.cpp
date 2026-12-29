#include "whip.h"
#include "enemy.h"
#include "effects.h"

#include <cmath>

void whip_attack(EnemySystem& enemies, float originX, float originY, float aimX, float aimY,
                 ExplosionSystem* explosions) {
    float dirX = aimX - originX;
    float dirY = aimY - originY;
    float length = std::sqrt(dirX * dirX + dirY * dirY);
    if (length < 0.001f) return;
    dirX /= length;
    dirY /= length;

    // A small square hitbox placed WHIP_RANGE along the aim direction,
    // simple stand-in for a melee swing arc.
    float hitX = originX + dirX * WHIP_RANGE - 20.0f;
    float hitY = originY + dirY * WHIP_RANGE - 20.0f;
    float hitSize = 40.0f;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_system_melee_hit(enemies.enemies[i], hitX, hitY, hitSize, hitSize, WHIP_DAMAGE, explosions);
    }
}
