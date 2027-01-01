#pragma once

enum class Sfx : int {
    Jump,
    WallKick,
    Shoot,
    EnemyHit,
    Printer,
    BossHit,
    Pickup,
    Explosion,
    Count,
};

void audio_init();
void audio_shutdown();
void audio_play(Sfx sfx, float volume = 1.0f);
