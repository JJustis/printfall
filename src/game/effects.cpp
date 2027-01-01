#include "effects.h"

#include <cmath>
#include <cstring>
#include <vector>

static const float EXPLOSION_DURATION = 0.42f;

// Pixel-art blast frames: hot white core -> ragged fireball -> broken ring of
// fire -> drifting chunks -> scattered smoke and embers.
static const char* EXPLOSION_FRAME_0[24] = {
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    ".............O..........",
    ".........Y.R.Y..........",
    "..........OOOOR.........",
    ".........OOYYOORY.......",
    "......OYOOYYYYOO........",
    ".......ROYYwwYYO........",
    "........OYYwwYYOR.......",
    "........OOYYYYOOYO......",
    ".......YROOYYOO.........",
    ".........ROOOO..........",
    "..........Y.R.Y.........",
    "..........O.............",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
};

static const char* EXPLOSION_FRAME_1[24] = {
    "........................",
    "........................",
    "........................",
    "........................",
    ".............RRR........",
    ".............RRR........",
    "........RO....OR........",
    ".....RRR.OOOOOOO........",
    ".....RROO.YY.YOOO.......",
    "......OO.YYYYYY.........",
    ".......OYYwwwwYYO.......",
    ".........YwwwwYYOORR....",
    "......OO.YwwwwYYOORRR...",
    ".....ROOYYwwwwYYOORRR...",
    "....RROOOYYYYYY.........",
    ".....RROOOY.YYOO........",
    "......RROO.OOOO.........",
    ".......R...OOOO.........",
    "............RRR.........",
    "............RR..........",
    "............R...........",
    "........................",
    "........................",
    "........................",
};

static const char* EXPLOSION_FRAME_2[24] = {
    "........................",
    "........................",
    "........................",
    "......rrr.....rRr.......",
    ".....rrrr.r..rk.R.......",
    "......r..OOOOOO.R.......",
    "......kRROO..OOO........",
    ".......OOY.YYYOO........",
    ".......RY.Y...OO........",
    "........Y.Y...O.YkOr....",
    ".....O.O......O.YOk.rR..",
    "...rO.OO.......YYOO.r.r.",
    "..k.O.OYY...........rkr.",
    "..rkr.OOYY.......OOkr...",
    "...r...YOO...Y...OO.....",
    "......OO.Y..YY.Y.O......",
    "......R.OOOY.OYO.O......",
    "......r.OOOO.O.OOR......",
    "......r..RO...OO........",
    "......kRrr.....rkr......",
    "........Rr..............",
    ".......rr...............",
    "........................",
    "........................",
};

static const char* EXPLOSION_FRAME_3[24] = {
    "........................",
    "...........O............",
    "..........rkr...........",
    "........................",
    "..........r.gg....k.....",
    "...rOr...r.O....Rr.O....",
    "......r......gOr.r......",
    "...rrk..........rg.r....",
    "......gk........kkg.....",
    ".....R.r................",
    ".................O......",
    "...................k....",
    ".....rR............R.r..",
    "..r..Rr..........R.rrrr.",
    "......Rg..........O.rr..",
    "....ggrR........r.......",
    "........gg.....rk.......",
    ".......rRkkRk...R.......",
    "........RRrr.r.kR.......",
    ".......rk.r...Rrr.......",
    ".......gOk......rr......",
    ".......k................",
    "........................",
    "........................",
};

static const char* EXPLOSION_FRAME_4[24] = {
    "........................",
    "..........gr............",
    ".........k...g..........",
    "....G......kR.....k.....",
    "............gk..k.k.k...",
    "...R...........k........",
    "..k.....R.....r....Rgk..",
    "....kk......g...........",
    "....G.......g.k.........",
    "....r.k......r.g...k....",
    "..G.......k..k.k.kG.....",
    "......g.r..........g....",
    "............rgg....k..r.",
    "...................k.g..",
    "......r.g.k.......k.....",
    "..g..r..k.......R.......",
    "..k.......g..k...R...g..",
    ".....G....G..R.g.g......",
    ".........g...gk.........",
    ".....k.k..........k.....",
    ".............g....k.....",
    ".......g....r.k.........",
    "........g..g....k.......",
    "........................",
};

static const char* HIT_FRAME_0[16] = {
    "................",
    "................",
    ".....O.YY.O.....",
    "......YYYY......",
    "......YwwY......",
    "..O...OwwO...O..",
    "...YY.YwwY.YY...",
    "...YYwwwwwwYY...",
    "...YYwwwwwwYY...",
    "...YY.YwwY.YY...",
    "..O...OwwO...O..",
    "......YwwY......",
    "......YYYY......",
    ".....O.YY.O.....",
    "................",
    "................",
};

static const char* HIT_FRAME_1[16] = {
    "................",
    "................",
    "..........R.....",
    "...RR...OR.R....",
    "...RROO.OOO.....",
    "...ROOYYYYO.....",
    "....OYYwwYY.....",
    ".....YwwwwYOO...",
    "....OYwwwwYOO.R.",
    "....OYYwwYYOR...",
    "..R.OOYYYY......",
    "..RRR..OOO......",
    ".......OO.R.....",
    "........RR......",
    ".........R......",
    "................",
};

static const char* HIT_FRAME_2[16] = {
    "................",
    "....O.....O.....",
    "....O...........",
    "...Y..O..OYR....",
    ".....R..........",
    "....R.R..YR.....",
    "..........RO.rO.",
    "..rr.......Y..YR",
    ".r.rO......R..r.",
    ".rr.OR....RRr...",
    "....RR..........",
    "....r.OO.RO.....",
    "....r.O..RrOO...",
    "....Or....rYO...",
    ".....r..........",
    "................",
};

static Pixel blast_char(char c) {
    switch (c) {
        case 'o': return { 90, 20, 20, 255 };
        case 'r': return { 160, 40, 30, 255 };
        case 'R': return { 220, 70, 35, 255 };
        case 'O': return { 255, 140, 45, 255 };
        case 'Y': return { 255, 205, 80, 255 };
        case 'w': return { 255, 250, 220, 255 };
        case 'g': return { 90, 84, 96, 255 };
        case 'G': return { 130, 124, 140, 255 };
        case 'k': return { 50, 46, 58, 255 };
        default:  return { 0, 0, 0, 0 };
    }
}

static SpriteTexture build_blast_frame(const char* rows[], int size) {
    static std::vector<std::vector<Pixel>> keepAlive; // pixel buffers must outlive upload call
    std::vector<Pixel> pixels((size_t)size * (size_t)size);

    for (int row = 0; row < size; row++) {
        const char* line = rows[row];
        int lineLen = (int)strlen(line);
        for (int col = 0; col < size; col++) {
            char c = (col < lineLen) ? line[col] : '.';
            pixels[(size_t)row * (size_t)size + (size_t)col] = blast_char(c);
        }
    }

    keepAlive.push_back(std::move(pixels));

    SpriteFrame frame;
    frame.pixels = keepAlive.back().data();
    frame.width = size;
    frame.height = size;

    return sprite_upload(frame);
}

BlastSprites blast_sprites_load() {
    BlastSprites sprites;
    sprites.explosion[0] = build_blast_frame(EXPLOSION_FRAME_0, 24);
    sprites.explosion[1] = build_blast_frame(EXPLOSION_FRAME_1, 24);
    sprites.explosion[2] = build_blast_frame(EXPLOSION_FRAME_2, 24);
    sprites.explosion[3] = build_blast_frame(EXPLOSION_FRAME_3, 24);
    sprites.explosion[4] = build_blast_frame(EXPLOSION_FRAME_4, 24);
    sprites.hit[0] = build_blast_frame(HIT_FRAME_0, 16);
    sprites.hit[1] = build_blast_frame(HIT_FRAME_1, 16);
    sprites.hit[2] = build_blast_frame(HIT_FRAME_2, 16);
    return sprites;
}


void explosion_system_spawn(ExplosionSystem& system, float x, float y, float radius) {
    Explosion explosion;
    explosion.x = x;
    explosion.y = y;
    explosion.maxRadius = radius;
    explosion.timer = EXPLOSION_DURATION;
    explosion.duration = EXPLOSION_DURATION;
    system.explosions.push_back(explosion);
}

ParticleSystem particle_system_create() {
    ParticleSystem system = {};
    for (int i = 0; i < MAX_PIXEL_PARTICLES; i++) {
        system.particles[i].life = 0.0f;
        system.particles[i].maxLife = 0.0f;
    }
    return system;
}

void particle_spawn(ParticleSystem& system, float x, float y, float velocityX, float velocityY,
                    float life, float size, float r, float g, float b, float gravity) {
    PixelParticle& p = system.particles[system.cursor];
    system.cursor = (system.cursor + 1) % MAX_PIXEL_PARTICLES;
    p.x = x;
    p.y = y;
    p.velocityX = velocityX;
    p.velocityY = velocityY;
    p.life = life;
    p.maxLife = life;
    p.size = size;
    p.gravity = gravity;
    p.r = r;
    p.g = g;
    p.b = b;
}

void particle_burst(ParticleSystem& system, float x, float y, int count, float baseAngle,
                    float cone, float speedMin, float speedMax, float life, float size,
                    float r, float g, float b, float gravity) {
    for (int i = 0; i < count; i++) {
        float h1 = std::sin((float)i * 12.9898f + x * 0.137f + y * 0.071f) * 43758.5453f;
        h1 -= std::floor(h1);
        float h2 = std::sin((float)i * 78.233f + x * 0.053f + y * 0.191f) * 24634.6345f;
        h2 -= std::floor(h2);
        float angle;
        if (count == 1) {
            angle = baseAngle + (h1 - 0.5f) * cone;
        } else {
            angle = baseAngle - cone * 0.5f + cone * ((float)i + 0.5f) / (float)count;
            angle += (h1 - 0.5f) * cone / (float)count;
        }
        float speed = speedMin + (speedMax - speedMin) * h2;
        float jitterLife = life * (0.7f + 0.3f * h1);
        particle_spawn(system, x, y, std::cos(angle) * speed, std::sin(angle) * speed,
                       jitterLife, size, r, g, b, gravity);
    }
}

void particle_system_update(ParticleSystem& system, float deltaTime) {
    for (int i = 0; i < MAX_PIXEL_PARTICLES; i++) {
        PixelParticle& p = system.particles[i];
        if (p.life <= 0.0f) continue;
        p.velocityY += p.gravity * deltaTime;
        p.x += p.velocityX * deltaTime;
        p.y += p.velocityY * deltaTime;
        p.life -= deltaTime;
        if (p.life < 0.0f) p.life = 0.0f;
    }
}

void explosion_system_update(ExplosionSystem& system, float deltaTime) {
    for (size_t i = 0; i < system.explosions.size();) {
        system.explosions[i].timer -= deltaTime;
        if (system.explosions[i].timer <= 0.0f) {
            system.explosions.erase(system.explosions.begin() + (long)i);
        } else {
            i++;
        }
    }
}
