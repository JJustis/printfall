#include "../platform/platform.h"
#include "renderer.h"
#include "player.h"
#include "player_sprites.h"
#include "checkpoint.h"
#include "checkpoint_sprites.h"
#include "bullet.h"
#include "bullet_sprites.h"
#include "effects.h"
#include "enemy.h"
#include "enemy_sprites.h"
#include "grenade.h"
#include "whip.h"
#include "weapon.h"
#include "tile.h"
#include "printer.h"
#include "printer_sprite.h"
#include "upgrade_sprites.h"
#include "intro.h"
#include "boss.h"
#include "starfield.h"
#include "ending.h"
#include "pickup.h"
#include "dropship.h"
#include "dropship_sprites.h"
#include "audio.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

static const float BULLET_SPEED = 800.0f;
static const float SPREAD_ANGLE = 0.18f; // radians; total cone is +/- this
static const float PIERCING_SPEED = 1000.0f;
static const float BOUNCING_SPEED = 800.0f;
static const float EXPLOSIVE_SPEED = 700.0f;
static const int ENEMY_CONTACT_DAMAGE = 1;
static const int ENEMY_BULLET_DAMAGE = 5;
static const int HAZARD_DAMAGE_PER_SECOND = 40;
static const float ENEMY_CONTACT_INVULN_TIME = 0.5f;
static const float ENEMY_BULLET_SIZE = 10.0f;

// Stomping a foe: land on its top surface to damage it and bounce off.
static const int STOMP_DAMAGE = 20;
static const float STOMP_BOUNCE_VELOCITY = -500.0f;
static const float STOMP_BOUNCE_VELOCITY_HELD = -650.0f;
static const float STOMP_FLASH_DURATION = 0.22f;

// One-time-use drops from defeated machine foes.
static const int TEMP_UPGRADE_SHOTS = 8;      // shots granted by a temp-upgrade drop
static const int MAX_BOMB_CHARGES = 3;
static const int BOMB_DAMAGE = 45;
static const int BOMB_BOSS_DAMAGE = 55;
static const float BOMB_RADIUS = 175.0f;
static const float BOMB_FLASH_DURATION = 0.36f;
static const float SHIELD_FLASH_DURATION = 0.30f;
static const float PICKUP_BANNER_TIME = 2.4f;

static unsigned int pf_rand(unsigned int& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static float pf_rand01(unsigned int& state) {
    return (float)(pf_rand(state) & 0xFFFFFFu) / (float)0xFFFFFFu;
}

static const float GRENADE_THROW_SPEED = 500.0f;
static const int GRENADE_DAMAGE = 40;
static const float GRENADE_SIZE = 10.0f;

// New weapon-style upgrades.
static const float GRENADE_VOLLEY_ANGLE = 0.17f; // fan half-angle between the three launcher shells
static const float LASER_RANGE = 640.0f;
static const float LASER_TICK_TIME = 0.09f;
static const int LASER_TICK_DAMAGE = 9;
static const int LASER_BOSS_TICK_DAMAGE = 12;
static const float ARC_RANGE = 520.0f;
static const float ARC_CHAIN_RANGE = 230.0f;
static const int ARC_DAMAGE = 22;
static const float ARC_FLASH_TIME = 0.18f;
static const int ARC_MAX_TARGETS = 3;

static const float WHIP_SWING_DURATION = 0.34f; // seconds for the animated plasma whip slash
static const float FIRE_FLASH_DURATION = 0.09f; // muzzle flash lifetime for guns

static const float TILE_SCALE = 2.0f;  // 16px source art drawn at 32px, chunky/pixelated
static const float SPRITE_SCALE = 2.0f; // 16px character art drawn at 32px

static const float CAMERA_SMOOTHING = 6.0f; // how quickly the camera eases toward the player

static const float LEVEL_CLIMB_HEIGHT = 2600.0f; // vertical distance to climb per level
static const float GANTRY_SCALE = 2.0f;
static const float HEAD_SCALE = 2.0f;
static const float CORE_SCALE = 2.0f;
static const float CORE_CENTER_OFFSET = 48.0f; // source row 24 * 2
static const float BOSS_WEAKPOINT_OFFSET_Y = PRINTER_HEAD_TOP_OFFSET + CORE_CENTER_OFFSET; // 64

enum class GamePhase {
    Playing,
    BossFight,
    UpgradeChoice,
    Victory,
};

static bool aabb_overlap(float ax, float ay, float aw, float ah,
                          float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}

static float clamp01(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static PlayerAnim pick_animation(const Player& player) {
    if (player.isWallSliding) {
        return PlayerAnim::Fall;
    }
    if (!player.onGround) {
        return (player.velocityY < 0.0f) ? PlayerAnim::Jump : PlayerAnim::Fall;
    }
    if (player.velocityX > 10.0f || player.velocityX < -10.0f) {
        return PlayerAnim::Run;
    }
    return PlayerAnim::Idle;
}

static void draw_centered_text(const char* text, float centerX, float y, float scale,
                                float r, float g, float b, float a = 1.0f) {
    float textWidth = renderer_text_width(text, scale);
    renderer_draw_text_screen(text, centerX - textWidth * 0.5f, y, scale, r, g, b, a);
}

static void draw_bar_screen(float x, float y, float width, float height, float fill,
                             float r, float g, float b) {
    fill = clamp01(fill);
    renderer_draw_rect_screen(x - 2.0f, y - 2.0f, width + 4.0f, height + 4.0f, 0.03f, 0.03f, 0.05f, 0.85f);
    renderer_draw_rect_screen(x, y, width, height, 0.18f, 0.18f, 0.22f, 0.95f);
    if (fill > 0.0f) {
        renderer_draw_rect_screen(x, y, width * fill, height, r, g, b, 1.0f);
        renderer_draw_rect_screen(x, y, width * fill, height * 0.35f, 1.0f, 1.0f, 1.0f, 0.18f);
    }
}

static const int SPACE_CHIP_VALUE = 250;

// Pick an open-air hover spot for a dropped mega chip: above the kill, fanned
// out, and kept clear of platforms so the player has to jump for it.
static void find_chip_spawn_position(const std::vector<Platform>& platforms, float dropX, float dropY,
                                      float cameraY, float viewHeight, float shaftWidth,
                                      float* outX, float* outY) {
    static const float offsets[][2] = {
        { 0.0f, -146.0f }, { -72.0f, -132.0f }, { 72.0f, -132.0f },
        { -112.0f, -156.0f }, { 112.0f, -156.0f }, { 0.0f, -192.0f },
        { -64.0f, -184.0f }, { 64.0f, -184.0f }, { 0.0f, -100.0f },
        { -124.0f, -104.0f }, { 124.0f, -104.0f },
    };
    const float margin = 46.0f;
    const float half = 14.0f;
    float minY = cameraY + 84.0f;
    float maxY = cameraY + viewHeight - 96.0f;
    if (maxY < minY) maxY = minY;

    for (const auto& off : offsets) {
        float x = dropX + off[0];
        float y = dropY + off[1];
        if (x < 30.0f) x = 30.0f;
        if (x > shaftWidth - 30.0f) x = shaftWidth - 30.0f;
        if (y < minY) y = minY;
        if (y > maxY) y = maxY;

        bool clear = true;
        for (const Platform& plat : platforms) {
            if (plat.broken) continue;
            if (x + half > plat.x - margin && x - half < plat.x + plat.width + margin &&
                y + half > plat.y - margin && y - half < plat.y + plat.height + margin) {
                clear = false;
                break;
            }
        }
        if (clear) {
            *outX = x;
            *outY = y;
            return;
        }
    }

    float fallbackX = dropX;
    if (fallbackX < 30.0f) fallbackX = 30.0f;
    if (fallbackX > shaftWidth - 30.0f) fallbackX = shaftWidth - 30.0f;
    float fallbackY = dropY - 146.0f;
    if (fallbackY < minY) fallbackY = minY;
    if (fallbackY > maxY) fallbackY = maxY;
    *outX = fallbackX;
    *outY = fallbackY;
}

static void draw_hud(int playerHealth, int level, float climbProgress,
                      WeaponType activeWeapon, BulletUpgrade activeUpgrade,
                      BulletUpgrade tempUpgrade, int tempShotsLeft,
                      int bombCharges, bool hasShield, int credits,
                      const Boss& boss, GamePhase phase,
                      int windowWidth, int windowHeight) {
    // Health.
    renderer_draw_text_screen("HP", 16.0f, 14.0f, 2.0f, 1.0f, 1.0f, 1.0f);
    float healthFraction = (float)playerHealth / 100.0f;
    float hr = 0.25f + (1.0f - healthFraction) * 0.7f;
    float hg = 0.25f + healthFraction * 0.6f;
    draw_bar_screen(52.0f, 14.0f, 150.0f, 14.0f, healthFraction, hr, hg, 0.3f);

    // Weapon + upgrade readout.
    char weaponLine[48];
    snprintf(weaponLine, sizeof(weaponLine), "WEAPON: %s", weapon_name(activeWeapon));
    renderer_draw_text_screen(weaponLine, 16.0f, 38.0f, 1.5f, 0.85f, 0.9f, 1.0f);

    char upgradeLine[48];
    snprintf(upgradeLine, sizeof(upgradeLine), "UPGRADE: %s", bullet_upgrade_name(activeUpgrade));
    renderer_draw_text_screen(upgradeLine, 16.0f, 58.0f, 1.5f, 0.65f, 0.95f, 0.8f);

    // One-time temp upgrade charges.
    if (tempShotsLeft > 0) {
        char tempLine[48];
        snprintf(tempLine, sizeof(tempLine), "TEMP: %s x%d", bullet_upgrade_name(tempUpgrade),
                 tempShotsLeft);
        renderer_draw_text_screen(tempLine, 16.0f, 78.0f, 1.5f, 1.0f, 0.85f, 0.35f);
    }

    // Stored one-time abilities, right-aligned below the printer bar.
    if (bombCharges > 0 || hasShield) {
        char abilityLine[48];
        if (bombCharges > 0 && hasShield) {
            snprintf(abilityLine, sizeof(abilityLine), "G: BOMB x%d  SHIELD", bombCharges);
        } else if (bombCharges > 0) {
            snprintf(abilityLine, sizeof(abilityLine), "G: BOMB x%d", bombCharges);
        } else {
            snprintf(abilityLine, sizeof(abilityLine), "SHIELD");
        }
        float abilityWidth = renderer_text_width(abilityLine, 1.5f);
        renderer_draw_text_screen(abilityLine, (float)windowWidth - 16.0f - abilityWidth, 58.0f,
                                  1.5f, 0.55f, 0.85f, 1.0f);
    }

    // Space credits from mega chips, right-aligned under the printer bar.
    char creditLine[32];
    snprintf(creditLine, sizeof(creditLine), "CREDITS %d", credits);
    float creditWidth = renderer_text_width(creditLine, 1.5f);
    float creditX = (float)windowWidth - 16.0f - creditWidth;
    renderer_draw_text_screen(creditLine, creditX, 78.0f, 1.5f, 1.0f, 0.86f, 0.35f);
    // Tiny gold chip glyph before the number.
    renderer_draw_rect(creditX - 16.0f, 82.0f, 10.0f, 10.0f, 1.0f, 0.80f, 0.26f, 1.0f);
    renderer_draw_rect(creditX - 14.0f, 84.0f, 6.0f, 6.0f, 0.06f, 0.09f, 0.16f, 1.0f);
    renderer_draw_rect(creditX - 13.0f, 86.0f, 4.0f, 2.0f, 0.42f, 0.95f, 1.0f, 1.0f);

    // Level number.
    char levelLine[32];
    snprintf(levelLine, sizeof(levelLine), "LEVEL %d/%d", level, BOSS_COUNT);
    draw_centered_text(levelLine, (float)windowWidth * 0.5f, 14.0f, 2.0f, 1.0f, 0.95f, 0.8f);

    // Printer / climb progress.
    char progressLine[32];
    snprintf(progressLine, sizeof(progressLine), "PRINTER %d%%", (int)(climbProgress * 100.0f));
    float progressWidth = renderer_text_width(progressLine, 1.5f);
    renderer_draw_text_screen(progressLine, (float)windowWidth - 16.0f - progressWidth, 14.0f,
                              1.5f, 0.6f, 0.9f, 1.0f);
    draw_bar_screen((float)windowWidth - 176.0f, 36.0f, 160.0f, 10.0f, climbProgress,
                    0.3f, 0.75f, 1.0f);

    // Boss bar (bottom of the screen so it never covers the printer head).
    if (phase == GamePhase::BossFight) {
        float baseY = (float)windowHeight - 92.0f;
        float accentR = 1.0f, accentG = 0.45f, accentB = 0.35f;
        boss_accent_color(boss.type, &accentR, &accentG, &accentB);

        draw_centered_text(boss_name(boss.type), (float)windowWidth * 0.5f, baseY - 56.0f, 2.0f,
                           accentR, accentG, accentB);

        if (boss.weakPointExposed) {
            float blink = 0.65f + 0.35f * std::sin(boss.exposureTimer * 12.0f);
            draw_centered_text(boss_hint(boss), (float)windowWidth * 0.5f, baseY - 28.0f, 2.0f,
                               1.0f, 0.9f, 0.3f, blink);
        } else {
            draw_centered_text(boss_hint(boss), (float)windowWidth * 0.5f, baseY - 28.0f, 2.0f,
                               1.0f, 0.7f, 0.3f);
        }

        renderer_draw_text_screen("BOSS", 148.0f, baseY, 2.0f, 1.0f, 0.4f, 0.4f);
        float bossFraction = (float)boss.health / (float)boss.maxHealth;
        draw_bar_screen(208.0f, baseY, 304.0f, 14.0f, bossFraction, 0.95f, 0.2f, 0.2f);

        if (boss.weakPointExposed) {
            float windowFraction = boss.exposureDuration > 0.0f
                                       ? clamp01(boss.exposureTimer / boss.exposureDuration)
                                       : 0.0f;
            draw_bar_screen(260.0f, baseY + 20.0f, 200.0f, 6.0f, windowFraction,
                            1.0f, 0.85f, 0.25f);
        } else {
            float windowFraction = boss.stateDuration > 0.0f
                                       ? clamp01(boss.stateTimer / boss.stateDuration)
                                       : 0.0f;
            draw_bar_screen(260.0f, baseY + 20.0f, 200.0f, 6.0f, windowFraction,
                            1.0f, 0.55f, 0.2f);
        }
    }
}

static void upgrade_accent(BulletUpgrade upgrade, float* r, float* g, float* b) {
    switch (upgrade) {
        case BulletUpgrade::Spread:       *r = 0.45f; *g = 0.88f; *b = 1.0f;  break;
        case BulletUpgrade::Piercing:     *r = 0.40f; *g = 1.0f;  *b = 0.85f; break;
        case BulletUpgrade::Bouncing:     *r = 0.50f; *g = 1.0f;  *b = 0.55f; break;
        case BulletUpgrade::Explosive:    *r = 1.0f;  *g = 0.62f; *b = 0.22f; break;
        case BulletUpgrade::MultiGrenade: *r = 1.0f;  *g = 0.50f; *b = 0.25f; break;
        case BulletUpgrade::Laser:        *r = 0.35f; *g = 0.95f; *b = 1.0f;  break;
        case BulletUpgrade::Arc:          *r = 1.0f;  *g = 0.90f; *b = 0.35f; break;
        default:                          *r = 1.0f;  *g = 1.0f;  *b = 1.0f;  break;
    }
}

// Chunky beveled pixel panel with riveted frame and cut corners.
static void draw_pixel_panel(float x, float y, float w, float h,
                              float fr, float fg, float fb, float fillR, float fillG, float fillB) {
    renderer_draw_rect_screen(x + 4.0f, y + 5.0f, w, h, 0.0f, 0.0f, 0.0f, 0.55f);
    renderer_draw_rect_screen(x, y, w, h, 0.03f, 0.035f, 0.07f, 1.0f);
    renderer_draw_rect_screen(x + 2.0f, y + 2.0f, w - 4.0f, h - 4.0f, fr * 0.55f, fg * 0.55f, fb * 0.55f, 1.0f);
    renderer_draw_rect_screen(x + 4.0f, y + 4.0f, w - 8.0f, h - 8.0f, fr, fg, fb, 1.0f);
    renderer_draw_rect_screen(x + 6.0f, y + 6.0f, w - 12.0f, h - 12.0f, fillR, fillG, fillB, 1.0f);
    renderer_draw_rect_screen(x + 6.0f, y + 6.0f, w - 12.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.16f);
    renderer_draw_rect_screen(x + 6.0f, y + h - 10.0f, w - 12.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.35f);
    renderer_draw_rect_screen(x + 6.0f, y + 6.0f, 3.0f, h - 12.0f, 1.0f, 1.0f, 1.0f, 0.08f);
    renderer_draw_rect_screen(x + w - 9.0f, y + 6.0f, 3.0f, h - 12.0f, 0.0f, 0.0f, 0.0f, 0.28f);
    // Notched corners + rivets.
    renderer_draw_rect_screen(x, y, 4.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    renderer_draw_rect_screen(x + 10.0f, y + 10.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
    renderer_draw_rect_screen(x + w - 14.0f, y + 10.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
    renderer_draw_rect_screen(x + 10.0f, y + h - 14.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
    renderer_draw_rect_screen(x + w - 14.0f, y + h - 14.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
    renderer_draw_rect_screen(x + 11.0f, y + 11.0f, 2.0f, 2.0f, 0.75f, 0.8f, 0.95f, 0.8f);
    renderer_draw_rect_screen(x + w - 13.0f, y + 11.0f, 2.0f, 2.0f, 0.75f, 0.8f, 0.95f, 0.8f);
    renderer_draw_rect_screen(x + 11.0f, y + h - 13.0f, 2.0f, 2.0f, 0.75f, 0.8f, 0.95f, 0.8f);
    renderer_draw_rect_screen(x + w - 13.0f, y + h - 13.0f, 2.0f, 2.0f, 0.75f, 0.8f, 0.95f, 0.8f);
}

static void draw_upgrade_choices(BulletUpgrade activeUpgrade, const SpriteTexture* upgradeIcons,
                                  int windowWidth, int windowHeight, float elapsedTime) {
    const int COUNT = (int)BulletUpgrade::Count - 1;
    float w = (float)windowWidth;
    float h = (float)windowHeight;

    // Dim the arena with retro scanline bands.
    renderer_draw_rect_screen(0.0f, 0.0f, w, h, 0.015f, 0.02f, 0.045f, 0.93f);
    for (int y = 0; y < windowHeight; y += 6) {
        renderer_draw_rect_screen(0.0f, (float)y, w, 2.0f, 0.04f, 0.07f, 0.14f, 0.30f);
    }

    // Header panel.
    float headerW = 560.0f;
    float headerX = (w - headerW) * 0.5f;
    float headerY = 10.0f;
    float headerH = 84.0f;
    draw_pixel_panel(headerX, headerY, headerW, headerH, 0.30f, 0.75f, 1.0f, 0.07f, 0.10f, 0.18f);
    draw_centered_text("BOSS DEFEATED", w * 0.5f, headerY + 11.0f, 1.5f, 1.0f, 0.80f, 0.32f);
    draw_centered_text("CHOOSE UPGRADE", w * 0.5f, headerY + 30.0f, 3.0f, 1.0f, 0.96f, 0.82f);
    draw_centered_text("PRESS 1 - 7", w * 0.5f, headerY + 62.0f, 1.5f, 0.65f, 0.85f, 1.0f);

    const float cardW = 302.0f;
    const float gapX = 16.0f;
    const float gapY = 10.0f;
    const float topY = 102.0f;
    const float footerY = h - 38.0f;
    float cardH = (footerY - 12.0f - topY - gapY * 3.0f) / 4.0f;
    if (cardH > 150.0f) cardH = 150.0f;
    if (cardH < 112.0f) cardH = 112.0f;
    const float leftX = (w - (cardW * 2.0f + gapX)) * 0.5f;

    for (int i = 0; i < COUNT; i++) {
        BulletUpgrade upgrade = (BulletUpgrade)(i + 1);
        bool selected = (upgrade == activeUpgrade);
        int col = i % 2;
        int row = i / 2;
        float x = leftX + (float)col * (cardW + gapX);
        float y = topY + (float)row * (cardH + gapY);

        float ar, ag, ab;
        upgrade_accent(upgrade, &ar, &ag, &ab);
        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 7.0f);

        // Drop shadow.
        renderer_draw_rect_screen(x + 5.0f, y + 6.0f, cardW, cardH, 0.0f, 0.0f, 0.0f, 0.55f);

        // Card body: dark navy plate with bright bevel and inner slot.
        float br = selected ? 1.0f : 0.28f;
        float bg = selected ? 0.85f : 0.42f;
        float bb = selected ? 0.35f : 0.68f;
        if (selected) {
            br = 0.55f + 0.45f * pulse;
            bg = 0.80f + 0.15f * pulse;
            bb = 0.25f + 0.20f * pulse;
        }
        renderer_draw_rect_screen(x, y, cardW, cardH, 0.02f, 0.025f, 0.05f, 1.0f);
        renderer_draw_rect_screen(x + 2.0f, y + 2.0f, cardW - 4.0f, cardH - 4.0f, br, bg, bb, 1.0f);
        renderer_draw_rect_screen(x + 5.0f, y + 5.0f, cardW - 10.0f, cardH - 10.0f,
                                  selected ? 0.10f : 0.075f,
                                  selected ? 0.11f : 0.09f,
                                  selected ? 0.20f : 0.16f, 1.0f);
        renderer_draw_rect_screen(x + 5.0f, y + 5.0f, cardW - 10.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.12f);
        renderer_draw_rect_screen(x + 5.0f, y + cardH - 10.0f, cardW - 10.0f, 5.0f, 0.0f, 0.0f, 0.0f, 0.35f);

        // Rivets.
        renderer_draw_rect_screen(x + 9.0f, y + 9.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
        renderer_draw_rect_screen(x + cardW - 13.0f, y + 9.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
        renderer_draw_rect_screen(x + 9.0f, y + cardH - 13.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
        renderer_draw_rect_screen(x + cardW - 13.0f, y + cardH - 13.0f, 4.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);

        // Selected corner brackets.
        if (selected) {
            float cl = 22.0f;
            float rr = 0.55f + 0.45f * pulse;
            float gg = 0.90f;
            renderer_draw_rect_screen(x - 3.0f, y - 3.0f, cl, 5.0f, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x - 3.0f, y - 3.0f, 5.0f, cl, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x + cardW + 3.0f - cl, y - 3.0f, cl, 5.0f, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x + cardW - 2.0f, y - 3.0f, 5.0f, cl, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x - 3.0f, y + cardH - 2.0f, cl, 5.0f, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x - 3.0f, y + cardH + 3.0f - cl, 5.0f, cl, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x + cardW + 3.0f - cl, y + cardH - 2.0f, cl, 5.0f, rr, gg, 0.35f, 1.0f);
            renderer_draw_rect_screen(x + cardW - 2.0f, y + cardH + 3.0f - cl, 5.0f, cl, rr, gg, 0.35f, 1.0f);
        }

        // Icon plate on the left: recessed dark slot with glowing rim.
        float plateSize = 84.0f;
        float plateX = x + 16.0f;
        float plateY = y + (cardH - plateSize) * 0.5f;
        renderer_draw_rect_screen(plateX - 3.0f, plateY - 3.0f, plateSize + 6.0f, plateSize + 6.0f,
                                  ar * 0.9f, ag * 0.9f, ab * 0.9f, 0.55f + 0.35f * pulse);
        renderer_draw_rect_screen(plateX, plateY, plateSize, plateSize, 0.03f, 0.035f, 0.07f, 1.0f);
        renderer_draw_rect_screen(plateX + 3.0f, plateY + 3.0f, plateSize - 6.0f, plateSize - 6.0f,
                                  0.11f, 0.13f, 0.23f, 1.0f);
        renderer_draw_rect_screen(plateX + 3.0f, plateY + 3.0f, plateSize - 6.0f, 4.0f,
                                  ar, ag, ab, 0.25f);
        for (int k = 0; k < 4; k++) {
            float px = (k & 1) ? plateX + plateSize - 8.0f : plateX + 4.0f;
            float py = (k & 2) ? plateY + plateSize - 8.0f : plateY + 4.0f;
            renderer_draw_rect_screen(px, py, 4.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.7f);
            renderer_draw_rect_screen(px, py, 2.0f, 2.0f, 0.75f, 0.82f, 0.95f, 0.85f);
        }
        // 24x24 icon at 3x = 72px, centred on the 84px plate.
        sprite_draw_screen(upgradeIcons[i], plateX + 6.0f, plateY + 6.0f, 3.0f, false);

        // Key badge overlapping the plate's top-left.
        renderer_draw_rect_screen(x + 6.0f, y + 6.0f, 26.0f, 24.0f, 0.02f, 0.02f, 0.05f, 1.0f);
        renderer_draw_rect_screen(x + 8.0f, y + 8.0f, 22.0f, 20.0f,
                                  selected ? 1.0f : 0.22f,
                                  selected ? 0.82f : 0.28f,
                                  selected ? 0.28f : 0.42f, 1.0f);
        char keyText[4];
        snprintf(keyText, sizeof(keyText), "%d", i + 1);
        renderer_draw_text_screen(keyText, x + 13.0f, y + 11.0f, 2.0f,
                                  selected ? 0.06f : 0.92f,
                                  selected ? 0.06f : 0.95f,
                                  selected ? 0.10f : 1.0f);

        // Text column.
        float tx = x + 112.0f;
        renderer_draw_text_screen(bullet_upgrade_name(upgrade), tx, y + 16.0f, 2.0f,
                                  selected ? 1.0f : 0.95f,
                                  selected ? 0.96f : 0.93f,
                                  selected ? 0.78f : 0.85f);
        renderer_draw_text_screen(bullet_upgrade_description(upgrade), tx, y + 42.0f, 1.5f,
                                  0.72f, 0.82f, 0.95f);
        // Accent stripe under the description.
        renderer_draw_rect_screen(tx, y + 64.0f, 150.0f, 4.0f, 0.02f, 0.02f, 0.05f, 1.0f);
        renderer_draw_rect_screen(tx, y + 64.0f, 150.0f, 2.0f, ar, ag, ab, 0.85f);

        if (selected) {
            // Pulsing "EQUIPPED" tag.
            float tagOn = 0.65f + 0.35f * pulse;
            renderer_draw_rect_screen(tx, y + 78.0f, 104.0f, 24.0f, 0.04f, 0.16f, 0.08f, 0.95f);
            renderer_draw_rect_screen(tx, y + 78.0f, 104.0f, 3.0f, 0.35f, 1.0f, 0.55f, tagOn);
            renderer_draw_rect_screen(tx, y + 99.0f, 104.0f, 3.0f, 0.20f, 0.65f, 0.35f, tagOn);
            renderer_draw_text_screen("EQUIPPED", tx + 8.0f, y + 84.0f, 1.5f,
                                      0.45f, 1.0f, 0.60f, tagOn);
        } else {
            renderer_draw_text_screen("SELECT", tx, y + 84.0f, 1.5f, 0.50f, 0.62f, 0.82f);
        }
    }

    draw_centered_text("UPGRADES CAN BE CYCLED IN COMBAT WITH Q", w * 0.5f,
                       footerY, 1.5f, 0.55f, 0.65f, 0.85f);
    draw_centered_text("E SWITCHES WEAPON   -   G INK BOMB", w * 0.5f,
                       footerY + 20.0f, 1.5f, 0.45f, 0.55f, 0.75f);
}

// Renders the plasma whip-sword as a tapered, glowing, wavy energy lash from
// (handX, handY) along (dirX, dirY). Shared by the idle sway and attack swing.
static void draw_whip_strand(float handX, float handY, float dirX, float dirY, float length,
                             float waveAmp, float wavePhase, float thicknessScale, float alpha) {
    if (alpha <= 0.01f || length < 1.0f) return;
    float perpX = -dirY;
    float perpY = dirX;
    const int SEGMENTS = 12;
    float prevX = handX;
    float prevY = handY;
    for (int i = 1; i <= SEGMENTS; i++) {
        float t = (float)i / (float)SEGMENTS;
        float dist = length * t;
        float wave = std::sin(t * 7.0f - wavePhase) * waveAmp * t;
        float px = handX + dirX * dist + perpX * wave;
        float py = handY + dirY * dist + perpY * wave;
        float thick = (3.4f - 2.0f * t) * thicknessScale;
        float a = alpha * (1.0f - 0.30f * t);
        renderer_draw_line(prevX, prevY, px, py, thick * 2.6f, 0.95f, 0.25f, 0.85f, 0.25f * a);
        renderer_draw_line(prevX, prevY, px, py, thick * 1.5f, 0.98f, 0.40f, 0.90f, 0.85f * a);
        renderer_draw_line(prevX, prevY, px, py, thick * 0.65f, 1.0f, 0.88f, 1.0f, 0.95f * a);
        prevX = px;
        prevY = py;
    }
    renderer_draw_circle(prevX, prevY, 4.5f * thicknessScale, 1.0f, 0.65f, 0.98f, 0.55f * alpha);
    renderer_draw_circle(prevX, prevY, 2.0f * thicknessScale, 1.0f, 1.0f, 1.0f, 0.95f * alpha);
}

static void draw_idle_whip(float handX, float handY, bool facingLeft, float time) {
    float facing = facingLeft ? -1.0f : 1.0f;
    float angle = -1.95f + std::sin(time * 2.3f) * 0.10f; // curling up and behind
    float dirX = std::cos(angle) * facing;
    float dirY = std::sin(angle);
    float length = 43.0f + std::sin(time * 2.9f + 0.7f) * 3.0f;
    draw_whip_strand(handX, handY, dirX, dirY, length, 3.2f, time * 4.6f, 0.95f, 0.95f);
    renderer_draw_circle(handX, handY, 3.0f, 0.98f, 0.82f, 0.35f, 0.9f);
}

struct LaserBeam {
    bool active;
    float startX, startY;
    float endX, endY;
    float age;
};

struct ArcBolt {
    float x1, y1, x2, y2;
    float timer;
};

static float segment_point_dist_sq(float ax, float ay, float bx, float by, float px, float py) {
    float vx = bx - ax;
    float vy = by - ay;
    float wx = px - ax;
    float wy = py - ay;
    float len2 = vx * vx + vy * vy;
    float u = len2 > 1e-6f ? (wx * vx + wy * vy) / len2 : 0.0f;
    u = clamp01(u);
    float dx = px - (ax + vx * u);
    float dy = py - (ay + vy * u);
    return dx * dx + dy * dy;
}

static float ray_platform_distance(float ox, float oy, float dx, float dy, float maxDist,
                                   const std::vector<Platform>& platforms) {
    float best = maxDist;
    for (const Platform& p : platforms) {
        if (p.broken) continue;
        float tmin = 0.0f;
        float tmax = best;
        bool hit = true;
        if (std::fabs(dx) < 1e-6f) {
            if (ox < p.x || ox > p.x + p.width) hit = false;
        } else {
            float t1 = (p.x - ox) / dx;
            float t2 = (p.x + p.width - ox) / dx;
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) hit = false;
        }
        if (hit) {
            if (std::fabs(dy) < 1e-6f) {
                if (oy < p.y || oy > p.y + p.height) hit = false;
            } else {
                float t1 = (p.y - oy) / dy;
                float t2 = (p.y + p.height - oy) / dy;
                if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
                if (t1 > tmin) tmin = t1;
                if (t2 < tmax) tmax = t2;
                if (tmin > tmax) hit = false;
            }
        }
        if (hit && tmin > 0.001f && tmin < best) best = tmin;
    }
    return best;
}

static void fire_arc_taser(ArcBolt* bolts, float startX, float startY, float dirX, float dirY,
                           EnemySystem& enemies, Boss& boss, bool bossFight) {
    for (int i = 0; i < ARC_MAX_TARGETS; i++) bolts[i].timer = 0.0f;

    int usedEnemy[ARC_MAX_TARGETS];
    int usedSeg[ARC_MAX_TARGETS];
    int usedCount = 0;

    float fromX = startX;
    float fromY = startY;

    for (int hop = 0; hop < ARC_MAX_TARGETS; hop++) {
        float range = (hop == 0) ? ARC_RANGE : ARC_CHAIN_RANGE;
        float bestScore = 1e18f;
        float bestX = 0.0f, bestY = 0.0f;
        int bestKind = -1; // 0 = enemy body, 1 = centipede segment, 2 = boss
        int bestEnemy = -1;
        int bestSeg = -1;

        for (int e = 0; e < MAX_ENEMIES; e++) {
            const Enemy& enemy = enemies.enemies[e];
            if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) continue;
            if (enemy.type == EnemyType::Centipede) {
                if (!enemy.segmentsReady) continue;
                for (int s = 0; s < enemy.segmentCount; s++) {
                    if (!enemy.segAlive[s]) continue;
                    bool used = false;
                    for (int u = 0; u < usedCount; u++) {
                        if (usedEnemy[u] == e && usedSeg[u] == s) { used = true; break; }
                    }
                    if (used) continue;
                    float cx = enemy.segX[s];
                    float cy = enemy.segY[s];
                    float dx = cx - fromX;
                    float dy = cy - fromY;
                    float dist = std::sqrt(dx * dx + dy * dy);
                    if (dist > range) continue;
                    float score = dist;
                    if (hop == 0 && dist > 1.0f) {
                        float dot = (dx * dirX + dy * dirY) / dist;
                        if (dot < -0.35f) continue;
                        score -= 90.0f * dot;
                    }
                    if (score < bestScore) {
                        bestScore = score; bestX = cx; bestY = cy;
                        bestKind = 1; bestEnemy = e; bestSeg = s;
                    }
                }
            } else {
                bool used = false;
                for (int u = 0; u < usedCount; u++) {
                    if (usedEnemy[u] == e && usedSeg[u] == -1) { used = true; break; }
                }
                if (used) continue;
                float cx = enemy.x + enemy.width * 0.5f;
                float cy = enemy.y + enemy.height * 0.5f;
                float dx = cx - fromX;
                float dy = cy - fromY;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > range) continue;
                float score = dist;
                if (hop == 0 && dist > 1.0f) {
                    float dot = (dx * dirX + dy * dirY) / dist;
                    if (dot < -0.35f) continue;
                    score -= 90.0f * dot;
                }
                if (score < bestScore) {
                    bestScore = score; bestX = cx; bestY = cy;
                    bestKind = 0; bestEnemy = e; bestSeg = -1;
                }
            }
        }

        if (bossFight && boss.health > 0) {
            bool used = false;
            for (int u = 0; u < usedCount; u++) {
                if (usedEnemy[u] == -1) { used = true; break; }
            }
            if (!used) {
                float cx = boss.x;
                float cy = boss.y;
                float dx = cx - fromX;
                float dy = cy - fromY;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist <= range) {
                    float score = dist - 30.0f;
                    if (hop == 0 && dist > 1.0f) {
                        float dot = (dx * dirX + dy * dirY) / dist;
                        if (dot >= -0.35f) score -= 90.0f * dot;
                    }
                    if (score < bestScore) {
                        bestScore = score; bestX = cx; bestY = cy;
                        bestKind = 2; bestEnemy = -1; bestSeg = -1;
                    }
                }
            }
        }

        if (bestKind < 0) break;

        bolts[hop].x1 = fromX;
        bolts[hop].y1 = fromY;
        bolts[hop].x2 = bestX;
        bolts[hop].y2 = bestY;
        bolts[hop].timer = ARC_FLASH_TIME;

        if (bestKind == 2) {
            boss_damage(boss, ARC_DAMAGE);
        } else if (bestKind == 1) {
            enemy_system_damage_segment(enemies.enemies[bestEnemy], bestSeg, ARC_DAMAGE, nullptr);
        } else {
            enemy_system_damage(enemies.enemies[bestEnemy], ARC_DAMAGE, nullptr);
        }
        usedEnemy[usedCount] = bestEnemy;
        usedSeg[usedCount] = bestSeg;
        usedCount++;

        fromX = bestX;
        fromY = bestY;
    }
}

static void draw_pixel_lightning(const ArcBolt& bolt, float elapsedTime) {
    float alpha = clamp01(bolt.timer / ARC_FLASH_TIME);
    if (alpha <= 0.0f) return;
    float dx = bolt.x2 - bolt.x1;
    float dy = bolt.y2 - bolt.y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float nx = -dy / len;
    float ny = dx / len;
    const int STEPS = 9;
    float phase = std::floor(elapsedTime * 30.0f) * 1.7f;
    float prevX = bolt.x1;
    float prevY = bolt.y1;
    for (int i = 1; i <= STEPS; i++) {
        float u = (float)i / (float)STEPS;
        float jitter = (i == STEPS) ? 0.0f : std::sin(phase + (float)i * 2.3f + bolt.x1 * 0.07f) * 10.0f;
        float px = bolt.x1 + dx * u + nx * jitter;
        float py = bolt.y1 + dy * u + ny * jitter;
        // Chunky stepped pixel segments: wide gold glow, hot white core.
        int count = (int)(std::sqrt((px - prevX) * (px - prevX) + (py - prevY) * (py - prevY)) / 4.0f) + 1;
        for (int k = 0; k < count; k++) {
            float ku = (float)k / (float)count;
            float bx = std::floor((prevX + (px - prevX) * ku) / 2.0f) * 2.0f;
            float by = std::floor((prevY + (py - prevY) * ku) / 2.0f) * 2.0f;
            renderer_draw_rect(bx - 4.0f, by - 4.0f, 8.0f, 8.0f, 1.0f, 0.84f, 0.22f, 0.42f * alpha);
            renderer_draw_rect(bx - 3.0f, by - 3.0f, 6.0f, 6.0f, 1.0f, 0.95f, 0.45f, 0.95f * alpha);
            renderer_draw_rect(bx - 1.5f, by - 1.5f, 3.0f, 3.0f, 1.0f, 1.0f, 1.0f, alpha);
        }
        prevX = px;
        prevY = py;
    }
    renderer_draw_rect(bolt.x2 - 6.0f, bolt.y2 - 6.0f, 12.0f, 12.0f, 1.0f, 0.75f, 0.25f, 0.45f * alpha);
    renderer_draw_rect(bolt.x2 - 3.0f, bolt.y2 - 3.0f, 6.0f, 6.0f, 1.0f, 1.0f, 0.85f, 0.95f * alpha);
}

int main() {
    PlatformWindow* window = platform_create_window("Printfall", 720, 1080);

    srand((unsigned)time(nullptr));
    audio_init();

    SpriteTexture tileTexture = tile_create_platform_texture();
    SpriteTexture spikeTexture = tile_create_spike_texture();
    SpriteTexture breakTextures[3] = {
        tile_create_degrade_texture(0),
        tile_create_degrade_texture(1),
        tile_create_degrade_texture(2),
    };
    PrinterSpriteSet printerSprites = printer_sprites_load();
    SpriteTexture upgradeIcons[7] = {
        upgrade_sprite_create(BulletUpgrade::Spread),
        upgrade_sprite_create(BulletUpgrade::Piercing),
        upgrade_sprite_create(BulletUpgrade::Bouncing),
        upgrade_sprite_create(BulletUpgrade::Explosive),
        upgrade_sprite_create(BulletUpgrade::MultiGrenade),
        upgrade_sprite_create(BulletUpgrade::Laser),
        upgrade_sprite_create(BulletUpgrade::Arc),
    };
    SpriteTexture walkerTexture = enemy_sprite_create(EnemyType::Walker);
    SpriteTexture flyerTexture = enemy_sprite_create(EnemyType::Flyer);
    SpriteTexture turretTexture = enemy_sprite_create(EnemyType::Turret);
    SpriteTexture chargerTexture = enemy_sprite_create(EnemyType::Charger);
    SpriteTexture bomberTexture = enemy_sprite_create(EnemyType::Bomber);
    SpriteTexture wardenTexture = enemy_sprite_create(EnemyType::Warden);
    SpriteTexture centipedeHeadTexture = enemy_sprite_create_centipede_part(0);
    SpriteTexture centipedeBodyTexture = enemy_sprite_create_centipede_part(1);
    SpriteTexture centipedeTailTexture = enemy_sprite_create_centipede_part(2);
    HumanoidSprites humanoidFoe = enemy_sprites_create_humanoid(false);
    HumanoidSprites humanoidFriend = enemy_sprites_create_humanoid(true);
    HumanoidSprites humanoidCyborg = enemy_sprites_create_cyborg();
    SpriteTexture dropshipFriendTexture = dropship_sprite_create(false);
    SpriteTexture dropshipFoeTexture = dropship_sprite_create(true);
    const float ENEMY_SPRITE_SCALE = 2.0f;

    PlayerSpriteSet sprites = player_sprites_load();
    Starfield starfield = starfield_create();
    BlastSprites blasts = blast_sprites_load();
    const BulletSprites& bulletSprites = bullet_sprites_get();
    CheckpointSpriteSet checkpointSprites = checkpoint_sprites_load();
    const float CP_SCALE = 2.0f;

    bool introPlayed = false;
    if (!getenv("PRINTFALL_SKIP_INTRO")) {
        if (!intro_play(window, printerSprites, tileTexture)) {
            audio_shutdown();
            platform_destroy_window(window);
            return 0;
        }
        introPlayed = true;
    }
    float gameFadeIn = introPlayed ? 1.0f : 0.0f;

    // Vertical climbing shaft: platforms are stacked going up (decreasing y).
    // The shaft is as wide as the window so screen wraparound still applies
    // left/right, but there is no horizontal scrolling.
    const float shaftWidth = 720.0f;
    const float startY = 950.0f;

    bool shouldRestart = true;
    while (shouldRestart) {
        shouldRestart = false;

        Player player = player_create(shaftWidth * 0.5f - 24.0f, startY);
        BulletSystem bullets = bullet_system_create();
        BulletSystem enemyBullets = bullet_system_create();
        GrenadeSystem grenades = grenade_system_create();
        EnemySystem enemies = enemy_system_create();
        ExplosionSystem explosions = {};
        ParticleSystem particles = particle_system_create();
        LaserBeam laser = {};
        ArcBolt arcBolts[ARC_MAX_TARGETS] = {};
        float laserTickTimer = 0.0f;
        CheckpointSystem checkpoints = checkpoint_system_create();
        int normalPlatformsSinceCheckpoint = 0;

        std::vector<Platform> platforms = {
            { 0.0f, 1020.0f, shaftWidth, 60.0f },      // starting floor
            { 80.0f, 880.0f, 220.0f, 24.0f },
            { 420.0f, 760.0f, 220.0f, 24.0f },
        };

        Printer printer = printer_create(shaftWidth * 0.5f, startY - 220.0f);
        Boss boss = boss_create(boss_type_for_level(1), 1);

        double lastTime = platform_get_time_seconds();
        float cameraY = startY - 1080.0f * 0.5f; // starts centered on the player

        int playerHealth = 100;
        float playerInvulnTimer = 0.0f;

        WeaponType activeWeapon = WeaponType::Bullet;
        BulletUpgrade activeUpgrade = BulletUpgrade::Spread;
        if (const char* loadout = getenv("PRINTFALL_TEST_LOADOUT")) {
            int pick = atoi(loadout);
            if (pick >= 1 && pick < (int)BulletUpgrade::Count) activeUpgrade = (BulletUpgrade)pick;
        }
        float whipCooldownTimer = 0.0f;
        float whipSwingTimer = 0.0f;
        float whipAimDirX = 1.0f;
        float whipAimDirY = 0.0f;
        float fireFlashTimer = 0.0f;
        float fireFlashDirX = 1.0f;
        float fireFlashDirY = 0.0f;
        float playerAirTime = 0.0f;

        GamePhase phase = GamePhase::Playing;
        if (getenv("PRINTFALL_TEST_UPGRADE")) phase = GamePhase::UpgradeChoice;
        bool paused = false;
        int level = 1;
        float levelStartY = startY;
        float levelEndY = levelStartY - LEVEL_CLIMB_HEIGHT;
        float bestPlayerY = startY;
        float elapsedTime = 0.0f;
        float victoryTime = 0.0f;

        float lastSafeX = player.x;
        float lastSafeY = player.y;
        float bossRespawnX = player.x;
        float bossRespawnY = player.y;
        float stompFlashTimer = 0.0f;
        float stompFlashX = 0.0f;
        float stompFlashY = 0.0f;
        PickupSystem pickups = pickup_system_create();
        DropshipSystem ships = dropship_system_create(
            (unsigned int)(time(nullptr) * 40503u) ^ ((unsigned int)level * 0x85EBCA6Bu) ^ 0xD20F51D0u);
        if (getenv("PRINTFALL_TEST_DROPSHIP")) {
            ships.spawnTimer = 0.8f;
            ships.spawnIntervalMin = 1.8f;
            ships.spawnIntervalMax = 2.4f;
        }
        BulletUpgrade tempUpgrade = BulletUpgrade::None;
        int tempShotsLeft = 0;
        int bombCharges = 0;
        bool hasShield = false;
        int credits = 0;
        float shieldFlashTimer = 0.0f;
        float bombFlashTimer = 0.0f;
        float bombFlashX = 0.0f;
        float bombFlashY = 0.0f;
        char pickupBanner[64] = { 0 };
        float pickupBannerTimer = 0.0f;
        unsigned int dropRng = (unsigned int)(time(nullptr) * 2654435761u) ^
                                ((unsigned int)level * 0x9E3779B9u) ^ 0xA53C9E1Du;
        if (dropRng == 0) dropRng = 0x1234567u;

        if (const char* testVictory = getenv("PRINTFALL_TEST_VICTORY")) {
            phase = GamePhase::Victory;
            victoryTime = (float)atof(testVictory);
            level = BOSS_COUNT;
            levelStartY = startY - (float)(BOSS_COUNT - 1) * LEVEL_CLIMB_HEIGHT;
            levelEndY = levelStartY - LEVEL_CLIMB_HEIGHT;
            bestPlayerY = levelEndY;
        }

        if (const char* testBoss = getenv("PRINTFALL_TEST_BOSS")) {
            int idx = atoi(testBoss);
            if (idx >= 1 && idx <= BOSS_COUNT) {
                level = idx;
                levelStartY = startY - (float)(idx - 1) * LEVEL_CLIMB_HEIGHT;
                levelEndY = levelStartY - LEVEL_CLIMB_HEIGHT;
                boss = boss_create(boss_type_for_level(level), level);
                int w, h;
                platform_get_window_size(window, &w, &h);
                float floorY = levelEndY + 170.0f;
                platforms.push_back({ shaftWidth * 0.5f - 140.0f, floorY, 280.0f, 24.0f });
                player.x = shaftWidth * 0.5f - player.width * 0.5f;
                player.y = floorY - player.height - 1.0f;
                player.velocityX = 0.0f;
                player.velocityY = 0.0f;
                bestPlayerY = levelEndY;
                cameraY = player.y + player.height * 0.5f - (float)h * 0.5f;
                lastSafeX = player.x;
                lastSafeY = player.y;
            }
        }

        while (platform_pump_events(window)) {
            double currentTime = platform_get_time_seconds();
            double deltaTime = currentTime - lastTime;
            lastTime = currentTime;
            if (deltaTime > 0.05) deltaTime = 0.05; // avoid huge physics steps after a hitch
            float dt = (float)deltaTime;

            if (gameFadeIn > 0.0f) {
                gameFadeIn -= dt / 0.7f;
                if (gameFadeIn < 0.0f) gameFadeIn = 0.0f;
            }

            int width, height;
            platform_get_window_size(window, &width, &height);

            const InputState& input = platform_get_input(window);

            if (input.restartPressed) {
                shouldRestart = true;
                break;
            }
            if (input.pausePressed) {
                paused = !paused;
            }

            if (!paused) {
                elapsedTime += dt;

                if (phase == GamePhase::UpgradeChoice) {
                    if (input.numberPressed >= 1 &&
                        input.numberPressed <= (int)BulletUpgrade::Count - 1) {
                        activeUpgrade = (BulletUpgrade)input.numberPressed;
                        level++;
                        levelStartY = levelEndY;
                        levelEndY = levelStartY - LEVEL_CLIMB_HEIGHT;
                        bestPlayerY = player.y;
                        playerHealth += 20;
                        if (playerHealth > 100) playerHealth = 100;
                        boss = boss_create(boss_type_for_level(level), level);
                        bossRespawnX = player.x;
                        bossRespawnY = player.y;
                        phase = GamePhase::Playing;
                    }
                } else if (phase == GamePhase::Victory) {
                    // The arena stays frozen while the ending sequence plays;
                    // R restarts at any time.
                    victoryTime += dt;
                } else {
                    platform_system_update(platforms.data(), (int)platforms.size(), dt);

                    const InputState& liveInput = input;
                    player_update(player, liveInput, platforms.data(), (int)platforms.size(), dt, shaftWidth);

                    if (player.onGround) {
                        playerAirTime = 0.0f;
                    } else {
                        playerAirTime += dt;
                    }

                    // Camera simply follows the player vertically, keeping them in view.
                    float targetCameraY = player.y + player.height * 0.5f - (float)height * 0.5f;
                    cameraY += (targetCameraY - cameraY) * CAMERA_SMOOTHING * dt;

                    // Mouse position is in window coordinates; convert to world space.
                    float aimWorldX = input.mouseX;
                    float aimWorldY = input.mouseY + cameraY;

                    float playerCenterX = player.x + player.width * 0.5f;
                    float playerCenterY = player.y + player.height * 0.5f;

                    if (input.weaponCyclePressed) {
                        activeWeapon = weapon_next(activeWeapon);
                    }
                    if (input.upgradeCyclePressed) {
                        activeUpgrade = bullet_upgrade_next(activeUpgrade);
                    }

                    if (whipCooldownTimer > 0.0f) {
                        whipCooldownTimer -= dt;
                    }
                    if (whipSwingTimer > 0.0f) {
                        whipSwingTimer -= dt;
                        if (whipSwingTimer < 0.0f) whipSwingTimer = 0.0f;
                    }
                    if (fireFlashTimer > 0.0f) {
                        fireFlashTimer -= dt;
                        if (fireFlashTimer < 0.0f) fireFlashTimer = 0.0f;
                    }

                    if (input.firePressed) {
                        float dirX = aimWorldX - playerCenterX;
                        float dirY = aimWorldY - playerCenterY;
                        float length = std::sqrt(dirX * dirX + dirY * dirY);

                        if (length > 0.001f) {
                            dirX /= length;
                            dirY /= length;

                            // Turn to face the aim direction when attacking.
                            player.facingLeft = dirX < 0.0f;
                            audio_play(Sfx::Shoot);

                            switch (activeWeapon) {
                                case WeaponType::Bullet: {
                                    fireFlashTimer = FIRE_FLASH_DURATION;
                                    fireFlashDirX = dirX;
                                    fireFlashDirY = dirY;
                                    // A temp-upgrade drop overrides the equipped upgrade for
                                    // a limited number of shots, one charge per trigger pull.
                                    BulletUpgrade shotUpgrade = activeUpgrade;
                                    if (tempShotsLeft > 0) {
                                        shotUpgrade = tempUpgrade;
                                        if (shotUpgrade != BulletUpgrade::Laser) {
                                            tempShotsLeft--;
                                            if (tempShotsLeft <= 0) {
                                                tempShotsLeft = 0;
                                                tempUpgrade = BulletUpgrade::None;
                                            }
                                        }
                                    }
                                    switch (shotUpgrade) {
                                        case BulletUpgrade::Spread: {
                                            float signs[3] = { -1.0f, 0.0f, 1.0f };
                                            for (float sign : signs) {
                                                float angle = sign * SPREAD_ANGLE;
                                                float sx = dirX * std::cos(angle) - dirY * std::sin(angle);
                                                float sy = dirX * std::sin(angle) + dirY * std::cos(angle);
                                                bullet_system_spawn(bullets, playerCenterX, playerCenterY,
                                                                    sx * BULLET_SPEED, sy * BULLET_SPEED,
                                                                    BulletUpgrade::Spread, 7);
                                            }
                                            break;
                                        }
                                        case BulletUpgrade::Piercing:
                                            bullet_system_spawn(bullets, playerCenterX, playerCenterY,
                                                                dirX * PIERCING_SPEED, dirY * PIERCING_SPEED,
                                                                BulletUpgrade::Piercing, 12);
                                            break;
                                        case BulletUpgrade::Bouncing:
                                            bullet_system_spawn(bullets, playerCenterX, playerCenterY,
                                                                dirX * BOUNCING_SPEED, dirY * BOUNCING_SPEED,
                                                                BulletUpgrade::Bouncing, 10);
                                            break;
                                        case BulletUpgrade::Explosive:
                                            bullet_system_spawn(bullets, playerCenterX, playerCenterY,
                                                                dirX * EXPLOSIVE_SPEED, dirY * EXPLOSIVE_SPEED,
                                                                BulletUpgrade::Explosive, 12);
                                            break;
                                        case BulletUpgrade::MultiGrenade: {
                                            float baseAngle = std::atan2(dirY, dirX);
                                            float fan[3] = { -GRENADE_VOLLEY_ANGLE, 0.0f, GRENADE_VOLLEY_ANGLE };
                                            for (float offset : fan) {
                                                float a = baseAngle + offset;
                                                grenade_system_throw(grenades, playerCenterX, playerCenterY,
                                                                     std::cos(a) * GRENADE_THROW_SPEED * 0.92f,
                                                                     std::sin(a) * GRENADE_THROW_SPEED * 0.92f, false);
                                            }
                                            break;
                                        }
                                        case BulletUpgrade::Laser:
                                            // Sustained beam is driven by the held-fire logic below.
                                            break;
                                        case BulletUpgrade::Arc:
                                            fire_arc_taser(arcBolts, playerCenterX, playerCenterY, dirX, dirY,
                                                           enemies, boss, phase == GamePhase::BossFight);
                                            break;
                                        default:
                                            break;
                                    }
                                    particle_burst(particles, playerCenterX + dirX * 22.0f,
                                                   playerCenterY + dirY * 22.0f, 7,
                                                   std::atan2(dirY, dirX), 1.0f,
                                                   90.0f, 280.0f, 0.22f, 3.0f,
                                                   1.0f, 0.86f, 0.42f, 0.0f);
                                    break;
                                }
                                case WeaponType::Grenade:
                                    grenade_system_throw(grenades, playerCenterX, playerCenterY,
                                                          dirX * GRENADE_THROW_SPEED, dirY * GRENADE_THROW_SPEED, false);
                                    fireFlashTimer = FIRE_FLASH_DURATION;
                                    fireFlashDirX = dirX;
                                    fireFlashDirY = dirY;
                                    particle_burst(particles, playerCenterX + dirX * 20.0f,
                                                   playerCenterY + dirY * 20.0f, 6,
                                                   std::atan2(dirY, dirX), 1.0f,
                                                   70.0f, 220.0f, 0.24f, 3.0f,
                                                   0.55f, 0.90f, 0.55f, 120.0f);
                                    break;
                                case WeaponType::StickyBomb:
                                    grenade_system_throw(grenades, playerCenterX, playerCenterY,
                                                          dirX * GRENADE_THROW_SPEED, dirY * GRENADE_THROW_SPEED, true);
                                    fireFlashTimer = FIRE_FLASH_DURATION;
                                    fireFlashDirX = dirX;
                                    fireFlashDirY = dirY;
                                    particle_burst(particles, playerCenterX + dirX * 20.0f,
                                                   playerCenterY + dirY * 20.0f, 6,
                                                   std::atan2(dirY, dirX), 1.0f,
                                                   70.0f, 220.0f, 0.24f, 3.0f,
                                                   1.0f, 0.78f, 0.30f, 120.0f);
                                    break;
                                case WeaponType::Whip:
                                    if (whipCooldownTimer <= 0.0f) {
                                        whip_attack(enemies, playerCenterX, playerCenterY, aimWorldX, aimWorldY, &explosions);
                                        if (phase == GamePhase::BossFight) {
                                            float hitX = playerCenterX + dirX * WHIP_RANGE;
                                            float hitY = playerCenterY + dirY * WHIP_RANGE;
                                            boss_apply_area_damage(boss, hitX, hitY, 30.0f, WHIP_DAMAGE);
                                        }
                                        whipCooldownTimer = WHIP_COOLDOWN;
                                        whipSwingTimer = WHIP_SWING_DURATION;
                                        whipAimDirX = dirX;
                                        whipAimDirY = dirY;
                                    }
                                    break;
                                default:
                                    break;
                            }
                        }
                    }

                    // Sustained LASER BEAM upgrade: fires while the trigger is held.
                    laser.active = false;
                    bool wantBeam = false;
                    bool tempLaserBeam = false;
                    if (activeWeapon == WeaponType::Bullet && input.fireHeld) {
                        if (activeUpgrade == BulletUpgrade::Laser) {
                            wantBeam = true;
                        } else if (tempShotsLeft > 0 && tempUpgrade == BulletUpgrade::Laser) {
                            wantBeam = true;
                            tempLaserBeam = true;
                        }
                    }
                    if (wantBeam) {
                        float ldx = aimWorldX - playerCenterX;
                        float ldy = aimWorldY - playerCenterY;
                        float llen = std::sqrt(ldx * ldx + ldy * ldy);
                        if (llen < 0.001f) { ldx = player.facingLeft ? -1.0f : 1.0f; ldy = 0.0f; llen = 1.0f; }
                        ldx /= llen;
                        ldy /= llen;
                        float ox = playerCenterX + ldx * 20.0f;
                        float oy = playerCenterY + ldy * 20.0f;
                        float dist = ray_platform_distance(ox, oy, ldx, ldy, LASER_RANGE, platforms);
                        float ex = ox + ldx * dist;
                        float ey = oy + ldy * dist;
                        if (getenv("PRINTFALL_TEST_LASERDBG")) {
                            static int dbg = 0;
                            if (++dbg % 30 == 0) {
                                fprintf(stderr, "LASER aim=(%.1f,%.1f) mouse=(%.1f,%.1f) cam=%.1f pcen=(%.1f,%.1f) dir=(%.2f,%.2f) dist=%.1f ex=(%.1f,%.1f)\n",
                                        aimWorldX, aimWorldY, input.mouseX, input.mouseY, cameraY,
                                        playerCenterX, playerCenterY, ldx, ldy, dist, ex, ey);
                            }
                        }
                        laser.active = true;
                        laser.startX = ox;
                        laser.startY = oy;
                        laser.endX = ex;
                        laser.endY = ey;
                        laser.age += dt;

                        laserTickTimer -= dt;
                        if (laserTickTimer <= 0.0f) {
                            laserTickTimer = LASER_TICK_TIME;
                            for (int e = 0; e < MAX_ENEMIES; e++) {
                                Enemy& enemy = enemies.enemies[e];
                                if (!enemy.active || enemy.isBeingPrinted || enemy.friendly) continue;
                                if (enemy.type == EnemyType::Centipede) {
                                    if (!enemy.segmentsReady) continue;
                                    for (int s = 0; s < enemy.segmentCount; s++) {
                                        if (!enemy.segAlive[s]) continue;
                                        float d2 = segment_point_dist_sq(ox, oy, ex, ey,
                                                                         enemy.segX[s], enemy.segY[s]);
                                        if (d2 <= 17.0f * 17.0f) {
                                            enemy_system_damage_segment(enemy, s, LASER_TICK_DAMAGE, &explosions);
                                            particle_burst(particles, enemy.segX[s], enemy.segY[s], 3,
                                                           0.0f, 6.2831853f, 60.0f, 190.0f, 0.18f, 3.0f,
                                                           0.5f, 1.0f, 0.95f, 90.0f);
                                        }
                                    }
                                } else {
                                    float ecx = enemy.x + enemy.width * 0.5f;
                                    float ecy = enemy.y + enemy.height * 0.5f;
                                    float rad = std::max(enemy.width, enemy.height) * 0.5f + 4.0f;
                                    float d2 = segment_point_dist_sq(ox, oy, ex, ey, ecx, ecy);
                                    if (d2 <= rad * rad) {
                                        enemy_system_damage(enemy, LASER_TICK_DAMAGE, &explosions);
                                        particle_burst(particles, ecx, ecy, 3, 0.0f, 6.2831853f,
                                                       60.0f, 190.0f, 0.18f, 3.0f, 0.5f, 1.0f, 0.95f, 90.0f);
                                    }
                                }
                            }
                            if (phase == GamePhase::BossFight && boss.health > 0) {
                                float brad = std::max(boss.width, boss.height) * 0.5f + 8.0f;
                                float d2 = segment_point_dist_sq(ox, oy, ex, ey, boss.x, boss.y);
                                if (d2 <= brad * brad) {
                                    int dealt = boss_damage(boss, LASER_BOSS_TICK_DAMAGE);
                                    if (dealt > 0) {
                                        particle_burst(particles, boss.x, boss.y, 4, 0.0f, 6.2831853f,
                                                       70.0f, 220.0f, 0.2f, 3.0f, 0.5f, 1.0f, 0.95f, 90.0f);
                                    }
                                }
                            }
                            particle_burst(particles, ex, ey, 3, 0.0f, 6.2831853f,
                                           50.0f, 170.0f, 0.18f, 3.0f, 0.55f, 1.0f, 0.95f, 60.0f);
                            if (tempLaserBeam) {
                                tempShotsLeft--;
                                if (tempShotsLeft <= 0) {
                                    tempShotsLeft = 0;
                                    tempUpgrade = BulletUpgrade::None;
                                }
                            }
                        }
                    } else {
                        laserTickTimer = 0.0f;
                        laser.age = 0.0f;
                    }
                    for (int i = 0; i < ARC_MAX_TARGETS; i++) {
                        if (arcBolts[i].timer > 0.0f) {
                            arcBolts[i].timer -= dt;
                            if (arcBolts[i].timer < 0.0f) arcBolts[i].timer = 0.0f;
                        }
                    }

                    bullet_system_update(bullets, platforms.data(), (int)platforms.size(), dt);
                    bullet_system_update(enemyBullets, nullptr, 0, dt);
                    grenade_system_update(grenades, platforms.data(), (int)platforms.size(), enemies, dt);
                    enemy_system_update(enemies, enemyBullets, platforms.data(), (int)platforms.size(),
                                         dt, playerCenterX, playerCenterY);
                    enemy_system_handle_bullet_hits(enemies, bullets, explosions, &particles);
                    explosion_system_update(explosions, dt);
                    particle_system_update(particles, dt);

                    // Dropships: crew transports descend from space and set people
                    // down on platforms around the player.
                    if (phase == GamePhase::Playing) {
                        dropship_system_update(ships, enemies, platforms.data(),
                                                (int)platforms.size(), dt, playerCenterX,
                                                playerCenterY, cameraY, (float)height);
                    }

                    // Foe drops: one-time-use pickups fall, settle and expire.
                    pickup_system_update(pickups, platforms.data(), (int)platforms.size(), dt);
                    // Defeated machines roll for a drop.
                    {
                        float dropX = 0.0f, dropY = 0.0f;
                        bool dropBig = false;
                        while (enemy_system_pop_drop_event(&dropX, &dropY, &dropBig)) {
                            if (phase != GamePhase::Playing) continue;
                            float chance = dropBig ? 1.0f : 0.24f;
                            if (pf_rand01(dropRng) > chance) continue;
                            float roll = pf_rand01(dropRng);
                            PickupType dropType;
                            if (dropBig && roll < 0.50f) {
                                dropType = PickupType::SpaceChip;
                            } else if (roll < 0.30f) {
                                dropType = PickupType::SpaceChip;
                            } else if (roll < 0.62f) {
                                int pick = (int)(pf_rand01(dropRng) * 7.0f);
                                if (pick > 6) pick = 6;
                                dropType = (PickupType)pick;
                            } else if (roll < 0.84f) {
                                dropType = PickupType::InkBomb;
                            } else {
                                dropType = PickupType::AegisShield;
                            }
                            if (dropType == PickupType::SpaceChip) {
                                // Mega chips hover far from platforms so they take a jump to grab.
                                float chipX = dropX, chipY = dropY;
                                find_chip_spawn_position(platforms, dropX, dropY, cameraY,
                                                         (float)height, shaftWidth, &chipX, &chipY);
                                pickup_system_spawn_floating(pickups, dropType, chipX, chipY);
                            } else {
                                pickup_system_spawn(pickups, dropType, dropX, dropY);
                            }
                        }
                    }

                    // Collecting a drop arms a one-time upgrade charge or ability.
                    PickupType collected = PickupType::Count;
                    if (pickup_system_collect(pickups, player.x, player.y, player.width,
                                              player.height, &collected)) {
                        BulletUpgrade picked = pickup_bullet_upgrade(collected);
                        if (picked != BulletUpgrade::None) {
                            tempUpgrade = picked;
                            tempShotsLeft = TEMP_UPGRADE_SHOTS;
                            snprintf(pickupBanner, sizeof(pickupBanner), "TEMP %s  x%d",
                                     bullet_upgrade_name(picked), TEMP_UPGRADE_SHOTS);
                        } else if (collected == PickupType::InkBomb) {
                            if (bombCharges < MAX_BOMB_CHARGES) bombCharges++;
                            snprintf(pickupBanner, sizeof(pickupBanner),
                                     "INK BOMB x%d  -  PRESS G", bombCharges);
                        } else if (collected == PickupType::AegisShield) {
                            hasShield = true;
                            snprintf(pickupBanner, sizeof(pickupBanner), "AEGIS SHIELD");
                        } else if (collected == PickupType::SpaceChip) {
                            credits += SPACE_CHIP_VALUE;
                            snprintf(pickupBanner, sizeof(pickupBanner),
                                     "SPACE CREDIT +%d", SPACE_CHIP_VALUE);
                        }
                        pickupBannerTimer = PICKUP_BANNER_TIME;
                        audio_play(Sfx::Pickup);
                    }

                    // Stored ability: G detonates an Ink Bomb around the player.
                    if (input.abilityPressed && bombCharges > 0) {
                        bombCharges--;
                        explosion_system_spawn(explosions, playerCenterX, playerCenterY, BOMB_RADIUS);
                        bombFlashTimer = BOMB_FLASH_DURATION;
                        bombFlashX = playerCenterX;
                        bombFlashY = playerCenterY;
                        for (int e = 0; e < MAX_ENEMIES; e++) {
                            Enemy& enemy = enemies.enemies[e];
                            if (!enemy.active) continue;
                            enemy_system_area_damage(enemy, playerCenterX, playerCenterY,
                                                     BOMB_RADIUS, BOMB_DAMAGE, &explosions);
                        }
                        for (int i = 0; i < MAX_BULLETS; i++) {
                            Bullet& eb = enemyBullets.bullets[i];
                            if (!eb.active) continue;
                            float dx = eb.x - playerCenterX;
                            float dy = eb.y - playerCenterY;
                            if (dx * dx + dy * dy <= BOMB_RADIUS * BOMB_RADIUS) eb.active = false;
                        }
                        if (phase == GamePhase::BossFight) {
                            boss_apply_area_damage(boss, playerCenterX, playerCenterY,
                                                   BOMB_RADIUS, BOMB_BOSS_DAMAGE);
                        }
                        snprintf(pickupBanner, sizeof(pickupBanner), "INK BOMB!");
                        pickupBannerTimer = 1.2f;
                    }

                    if (pickupBannerTimer > 0.0f) {
                        pickupBannerTimer -= dt;
                        if (pickupBannerTimer < 0.0f) pickupBannerTimer = 0.0f;
                    }
                    if (shieldFlashTimer > 0.0f) {
                        shieldFlashTimer -= dt;
                        if (shieldFlashTimer < 0.0f) shieldFlashTimer = 0.0f;
                    }
                    if (bombFlashTimer > 0.0f) {
                        bombFlashTimer -= dt;
                        if (bombFlashTimer < 0.0f) bombFlashTimer = 0.0f;
                    }

                    if (phase == GamePhase::Playing) {
                        size_t platformsBefore = platforms.size();
                        printer_update(printer, platforms, enemies, cameraY, shaftWidth,
                                       playerCenterX, playerCenterY, level, dt);
                        // Every few newly printed stable platforms gets a checkpoint terminal.
                        for (size_t pi = platformsBefore; pi < platforms.size(); pi++) {
                            const Platform& np = platforms[pi];
                            if (np.type != PlatformType::Normal) continue;
                            normalPlatformsSinceCheckpoint++;
                            if (normalPlatformsSinceCheckpoint >= 3) {
                                normalPlatformsSinceCheckpoint = 0;
                                checkpoint_system_add(checkpoints, np.x, np.y, np.width,
                                                      (float)checkpointSprites.width * CP_SCALE,
                                                      (float)checkpointSprites.height * CP_SCALE,
                                                      player.width, player.height);
                            }
                        }
                    } else {
                        printer_sweep(printer, shaftWidth, dt);
                    }

                    // Grenade explosions damage any enemy within the blast radius,
                    // and the boss weak point if it is exposed nearby.
                    for (int g = 0; g < MAX_GRENADES; g++) {
                        const Grenade& grenade = grenades.grenades[g];
                        if (!grenade.exploded) continue;

                        explosion_system_spawn(explosions, grenade.x, grenade.y, grenade.explosionRadius);

                        if (phase == GamePhase::BossFight) {
                            boss_apply_area_damage(boss, grenade.x, grenade.y,
                                                   grenade.explosionRadius, GRENADE_DAMAGE);
                        }

                        for (int e = 0; e < MAX_ENEMIES; e++) {
                            Enemy& enemy = enemies.enemies[e];
                            if (!enemy.active) continue;
                            enemy_system_area_damage(enemy, grenade.x, grenade.y,
                                                     grenade.explosionRadius, GRENADE_DAMAGE,
                                                     &explosions);
                        }
                    }

                    // Boss fight state updates.
                    if (phase == GamePhase::BossFight) {
                        boss_apply_bullet_hits(boss, bullets, explosions);
                        boss_update(boss, dt, cameraY, shaftWidth, playerCenterX, playerCenterY,
                                    printer.x);

                        // The Borg cube drops solder cyborgs from its underside.
                        if (boss.dropPending) {
                            boss.dropPending = false;
                            int aliveCyborgs = 0;
                            for (int i = 0; i < MAX_ENEMIES; i++) {
                                const Enemy& e = enemies.enemies[i];
                                if (e.active && e.type == EnemyType::Humanoid && !e.friendly) aliveCyborgs++;
                            }
                            if (aliveCyborgs < 3) {
                                float lo = boss.dropX - 120.0f;
                                float hi = boss.dropX + 120.0f;
                                if (lo < 30.0f) lo = 30.0f;
                                if (hi > shaftWidth - 30.0f) hi = shaftWidth - 30.0f;
                                if (hi - lo < 80.0f) hi = lo + 80.0f;
                                enemy_system_spawn_humanoid(enemies, boss.dropX, boss.dropY, false,
                                                             lo, hi, 34, true);
                            }
                        }

                        if (boss.health <= 0) {
                            boss_clear_attacks(boss);
                            for (int i = 0; i < MAX_ENEMIES; i++) {
                                Enemy& e = enemies.enemies[i];
                                if (e.active && e.type == EnemyType::Humanoid && !e.friendly) e.active = false;
                            }
                            boss.weakPointExposed = false;
                            boss.state = BossState::Dormant;
                            boss_spawn_death_explosions(boss, explosions);
                            {
                                float ar = 1.0f, ag = 0.62f, ab = 0.25f;
                                boss_accent_color(boss.type, &ar, &ag, &ab);
                                for (int k = 0; k < 6; k++) {
                                    float ang = (float)k * 1.0471976f;
                                    particle_burst(particles, boss.x + std::cos(ang) * 34.0f,
                                                   boss.y + std::sin(ang) * 34.0f, 12, 0.0f, 6.2831853f,
                                                   90.0f, 380.0f, 0.65f, 4.0f, ar, ag, ab, 220.0f);
                                    particle_burst(particles, boss.x + std::cos(ang) * 24.0f,
                                                   boss.y + std::sin(ang) * 24.0f, 6, 0.0f, 6.2831853f,
                                                   40.0f, 160.0f, 0.85f, 5.0f, 0.58f, 0.56f, 0.64f, -30.0f);
                                }
                            }
                            phase = (level >= BOSS_COUNT) ? GamePhase::Victory
                                                          : GamePhase::UpgradeChoice;
                            victoryTime = 0.0f;
                        }
                    }

                    // Level completion: reaching the target height starts the boss fight.
                    if (phase == GamePhase::Playing) {
                        if (player.y < bestPlayerY) bestPlayerY = player.y;
                        if (bestPlayerY <= levelEndY) {
                            for (int i = 0; i < MAX_ENEMIES; i++) {
                                enemies.enemies[i].active = false;
                            }
                            enemy_system_clear_drop_events();
                            pickup_system_clear(pickups);
                            dropship_system_clear(ships);
                            bossRespawnX = player.onGround ? player.x : lastSafeX;
                            bossRespawnY = player.onGround ? player.y : lastSafeY;
                            boss_begin_fight(boss);
                            phase = GamePhase::BossFight;
                        }
                    }

                    if (player.onGround && !player.tookHazardDamageThisFrame && phase == GamePhase::Playing) {
                        lastSafeX = player.x;
                        lastSafeY = player.y;
                    }

                    // Checkpoint terminals: touching one arms it as the respawn point.
                    if (phase == GamePhase::Playing || phase == GamePhase::BossFight) {
                        if (checkpoint_system_update(checkpoints, player, dt)) {
                            const Checkpoint* armed = checkpoint_system_active(checkpoints);
                            if (armed) {
                                lastSafeX = armed->respawnX;
                                lastSafeY = armed->respawnY;
                            }
                        }
                    }

                    if (stompFlashTimer > 0.0f) {
                        stompFlashTimer -= dt;
                        if (stompFlashTimer < 0.0f) stompFlashTimer = 0.0f;
                    }

                    // Stomping: falling onto the top of a foe damages it and bounces
                    // the player upward instead of hurting them. Holding jump gives
                    // a higher rebound, and the double jump is refreshed.
                    bool stompedThisFrame = false;
                    if (player.velocityY > 0.0f) {
                        float prevBottom = player.y + player.height - player.velocityY * dt;
                        float stompHitX = 0.0f;
                        float stompHitY = 0.0f;
                        if (enemy_system_stomp(enemies, player.x, player.y, player.width,
                                               player.height, prevBottom, STOMP_DAMAGE,
                                               explosions, &stompHitX, &stompHitY)) {
                            player.velocityY = input.jump ? STOMP_BOUNCE_VELOCITY_HELD
                                                          : STOMP_BOUNCE_VELOCITY;
                            player.onGround = false;
                            player.timeSinceGrounded = 0.0f;
                            player.hasDoubleJumpAvailable = true;
                            stompedThisFrame = true;
                            stompFlashTimer = STOMP_FLASH_DURATION;
                            stompFlashX = stompHitX;
                            stompFlashY = stompHitY;
                        }
                    }

                    // Enemy contact damage and enemy bullet damage against the player,
                    // with brief invulnerability after any hit (or while rolling).
                    if (stompedThisFrame) {
                        // Bounced cleanly off a foe; no contact damage this frame.
                    } else if (playerInvulnTimer > 0.0f) {
                        playerInvulnTimer -= dt;
                    } else if (player.isInvulnerable) {
                        // Rolling: no damage, but don't advance the normal hit-invuln timer.
                    } else {
                        bool wasHit = false;
                        int pendingDamage = 0;

                        for (int i = 0; i < MAX_ENEMIES; i++) {
                            const Enemy& enemy = enemies.enemies[i];
                            if (!enemy.active) continue;
                            if (enemy_system_overlaps_box(enemy, player.x, player.y,
                                                          player.width, player.height)) {
                                pendingDamage += ENEMY_CONTACT_DAMAGE;
                                wasHit = true;
                                break;
                            }
                        }

                        if (!wasHit) {
                            for (int i = 0; i < MAX_BULLETS; i++) {
                                Bullet& bullet = enemyBullets.bullets[i];
                                if (!bullet.active) continue;
                                if (aabb_overlap(player.x, player.y, player.width, player.height,
                                                  bullet.x, bullet.y, 1.0f, 1.0f)) {
                                    pendingDamage += ENEMY_BULLET_DAMAGE;
                                    bullet.active = false;
                                    wasHit = true;
                                    break;
                                }
                            }
                        }

                        if (!wasHit && phase == GamePhase::BossFight) {
                            int bossHitDamage = 0;
                            if (boss_hazard_hits_player(boss, player.x, player.y,
                                                        player.width, player.height,
                                                        &bossHitDamage) ||
                                boss_shot_hits_player(boss, player.x, player.y,
                                                      player.width, player.height,
                                                      &bossHitDamage)) {
                                pendingDamage += bossHitDamage;
                                wasHit = true;
                            }
                        }

                        if (!wasHit && player.tookHazardDamageThisFrame) {
                            pendingDamage += (int)(HAZARD_DAMAGE_PER_SECOND * dt);
                            wasHit = true;
                        }

                        if (wasHit) {
                            if (hasShield && pendingDamage > 0) {
                                // One-time Aegis Shield absorbs the whole hit.
                                hasShield = false;
                                shieldFlashTimer = SHIELD_FLASH_DURATION;
                                snprintf(pickupBanner, sizeof(pickupBanner), "SHIELD BROKEN!");
                                pickupBannerTimer = 2.0f;
                            } else {
                                playerHealth -= pendingDamage;
                            }
                            playerInvulnTimer = ENEMY_CONTACT_INVULN_TIME;
                        }
                    }

                    if (playerHealth <= 0) {
                        if (phase == GamePhase::BossFight) {
                            // Boss fights restart at the arena entrance with attacks cleared.
                            player.x = bossRespawnX;
                            player.y = bossRespawnY;
                            boss_clear_attacks(boss);
                            playerHealth = 100;
                            playerInvulnTimer = 2.0f;
                        } else {
                            // Respawn at the active checkpoint, or last safe footing if none.
                            const Checkpoint* activeCheckpoint = checkpoint_system_active(checkpoints);
                            if (activeCheckpoint) {
                                player.x = activeCheckpoint->respawnX;
                                player.y = activeCheckpoint->respawnY;
                            } else {
                                player.x = lastSafeX;
                                player.y = lastSafeY;
                            }
                            playerHealth = 100;
                            playerInvulnTimer = 1.0f;
                        }
                        player.velocityX = 0.0f;
                        player.velocityY = 0.0f;
                        player.isRolling = false;
                        player.isInvulnerable = false;
                        player.isLedgeGrabbing = false;
                        player.isWallSliding = false;
                    }
                }
            } else {
                (void)dt;
            }

            renderer_begin_frame(width, height, 0.0f, cameraY);
            starfield_draw(starfield, cameraY, elapsedTime, width, height);

            float scaffoldHeight = tile_platform_visual_height(TILE_SCALE);

            for (const Platform& plat : platforms) {
                if (plat.broken) {
                    // Flicker back into view during the last moment before respawning.
                    bool reappearing = plat.respawnTimer >= 0.0f && plat.respawnTimer < 0.6f &&
                                        std::fmod(plat.respawnTimer, 0.15f) < 0.075f;
                    if (reappearing) {
                        renderer_draw_rect(plat.x, plat.y, plat.width, scaffoldHeight, 0.7f, 0.7f, 0.8f, 0.5f);
                    }
                    continue;
                }

                switch (plat.type) {
                    case PlatformType::Normal:
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        break;
                    case PlatformType::Bouncy:
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 4.0f, 0.9f, 0.7f, 0.1f);
                        break;
                    case PlatformType::Moving:
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 4.0f, 0.3f, 0.6f, 0.9f);
                        break;
                    case PlatformType::Tractor: {
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        // Roller belt along the top surface.
                        renderer_draw_rect(plat.x, plat.y, plat.width, 6.0f, 0.09f, 0.10f, 0.13f, 0.95f);
                        renderer_draw_rect(plat.x, plat.y + 6.0f, plat.width, 1.0f, 0.35f, 0.38f, 0.45f, 0.9f);
                        // Tread dashes crawling in the belt's direction.
                        float dir = plat.tractorSpeed >= 0.0f ? 1.0f : -1.0f;
                        float spacing = 24.0f;
                        float off = std::fmod(elapsedTime * std::fabs(plat.tractorSpeed), spacing);
                        if (off < 0.0f) off += spacing;
                        for (float bx = plat.x - spacing; bx < plat.x + plat.width + spacing; bx += spacing) {
                            float dx0 = bx + (dir > 0.0f ? off : (spacing - off));
                            if (dx0 < plat.x || dx0 + 12.0f > plat.x + plat.width) continue;
                            renderer_draw_rect(dx0, plat.y + 1.0f, 12.0f, 4.0f, 1.0f, 0.72f, 0.16f, 0.95f);
                            renderer_draw_rect(dir > 0.0f ? dx0 + 8.0f : dx0, plat.y + 2.0f, 4.0f, 2.0f,
                                               1.0f, 0.96f, 0.62f, 1.0f);
                        }
                        // Arrow showing which way the belt pulls.
                        float arrowY = plat.y + 3.0f;
                        if (dir > 0.0f) {
                            renderer_draw_triangle(plat.x + plat.width - 15.0f, arrowY - 5.0f,
                                                   plat.x + plat.width - 15.0f, arrowY + 5.0f,
                                                   plat.x + plat.width - 7.0f, arrowY,
                                                   1.0f, 0.86f, 0.35f, 0.95f);
                        } else {
                            renderer_draw_triangle(plat.x + 15.0f, arrowY - 5.0f,
                                                   plat.x + 15.0f, arrowY + 5.0f,
                                                   plat.x + 7.0f, arrowY,
                                                   1.0f, 0.86f, 0.35f, 0.95f);
                        }
                        break;
                    }
                    case PlatformType::Ice: {
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        // Frosted sheen over the scaffold and a glossy ice cap on top.
                        renderer_draw_rect(plat.x, plat.y, plat.width, scaffoldHeight, 0.55f, 0.82f, 1.0f, 0.16f);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 5.0f, 0.62f, 0.86f, 1.0f, 0.88f);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 1.5f, 0.92f, 0.98f, 1.0f, 0.9f);
                        // Twinkling glints sliding along the cap.
                        for (float gx = plat.x + 8.0f; gx < plat.x + plat.width - 12.0f; gx += 46.0f) {
                            float tw = 0.5f + 0.5f * std::sin(elapsedTime * 3.4f + gx * 0.11f);
                            renderer_draw_rect(gx, plat.y + 2.0f, 10.0f, 1.5f, 1.0f, 1.0f, 1.0f, 0.35f + 0.55f * tw);
                        }
                        // Icicles hanging from the underside.
                        float shimmer = 0.5f + 0.5f * std::sin(elapsedTime * 2.6f + plat.x * 0.05f);
                        for (float ix = plat.x + 5.0f; ix < plat.x + plat.width - 5.0f; ix += 22.0f) {
                            float len = 5.0f + 5.0f * std::fabs(std::sin(ix * 0.37f + plat.x * 0.02f));
                            float baseY = plat.y + scaffoldHeight - 2.0f;
                            renderer_draw_triangle(ix, baseY, ix + 7.0f, baseY, ix + 3.5f, baseY + len,
                                                   0.70f, 0.90f, 1.0f, 0.72f + 0.22f * shimmer);
                        }
                        break;
                    }
                    case PlatformType::Boost: {
                        tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 7.0f + plat.x * 0.05f);
                        // Faint mint glow rising off the pad.
                        renderer_draw_rect(plat.x, plat.y - 12.0f, plat.width, 14.0f,
                                           0.25f, 1.0f, 0.72f, 0.06f + 0.08f * pulse);
                        // Energised cap.
                        renderer_draw_rect(plat.x, plat.y, plat.width, 6.0f, 0.08f, 0.22f, 0.18f, 0.95f);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 5.0f, 0.22f, 0.95f, 0.72f, 0.80f + 0.18f * pulse);
                        renderer_draw_rect(plat.x, plat.y, plat.width, 1.5f, 0.78f, 1.0f, 0.92f, 0.95f);
                        // Chevrons racing outward from the centre toward both ends:
                        // the pad boosts your run in whichever direction you move.
                        float centerX = plat.x + plat.width * 0.5f;
                        float spacing = 22.0f;
                        float off = std::fmod(elapsedTime * 90.0f, spacing);
                        if (off < 0.0f) off += spacing;
                        for (float sgn = -1.0f; sgn <= 1.0f; sgn += 2.0f) {
                            for (float baseX = centerX; baseX < plat.x + plat.width - 4.0f; baseX += spacing) {
                                float cx = baseX + off;
                                if (sgn < 0.0f) cx = 2.0f * centerX - cx;
                                if (cx < plat.x + 3.0f || cx > plat.x + plat.width - 9.0f) continue;
                                // Small triangular arrow pointing away from the centre.
                                float tipX = cx + sgn * 6.0f;
                                renderer_draw_triangle(cx, plat.y - 3.0f, cx, plat.y + 9.0f, tipX, plat.y + 3.0f,
                                                       0.60f, 1.0f, 0.84f, 0.90f);
                            }
                        }
                        break;
                    }
                    case PlatformType::Balance: {
                        float cx = plat.x + plat.width * 0.5f;
                        float halfW = plat.width * 0.5f;
                        // Central pivot pedestal and gusset under the plank.
                        renderer_draw_rect(cx - 5.0f, plat.y + 6.0f, 10.0f, 30.0f, 0.16f, 0.18f, 0.24f, 1.0f);
                        renderer_draw_triangle(cx - 20.0f, plat.y + 38.0f, cx + 20.0f, plat.y + 38.0f,
                                               cx, plat.y + 8.0f, 0.21f, 0.24f, 0.31f, 1.0f);
                        renderer_draw_rect(cx - 20.0f, plat.y + 38.0f, 40.0f, 4.0f, 0.30f, 0.33f, 0.42f, 1.0f);
                        // Tilted plank drawn in 4px columns so it visibly rocks
                        // around the pivot as the player's weight shifts.
                        for (float sx = plat.x; sx < plat.x + plat.width; sx += 4.0f) {
                            float u = ((sx + 2.0f) - cx) / halfW;
                            if (u < -1.0f) u = -1.0f;
                            if (u > 1.0f) u = 1.0f;
                            float y = plat.y + plat.tilt * BALANCE_MAX_DROP * u;
                            float w = plat.x + plat.width - sx;
                            if (w > 4.0f) w = 4.0f;
                            renderer_draw_rect(sx, y, w, 8.0f, 0.30f, 0.33f, 0.42f, 1.0f);
                            renderer_draw_rect(sx, y, w, 2.0f, 0.80f, 0.74f, 0.44f, 1.0f);
                            renderer_draw_rect(sx, y + 8.0f, w, 2.0f, 0.13f, 0.14f, 0.19f, 1.0f);
                            int rel = (int)(sx - plat.x);
                            if (rel % 24 < 4) {
                                renderer_draw_rect(sx + 1.0f, y + 3.0f, 2.0f, 2.0f, 0.94f, 0.88f, 0.60f, 1.0f);
                            }
                        }
                        // Pivot bolt on top of the plank.
                        renderer_draw_circle(cx, plat.y + 2.0f, 4.0f, 0.82f, 0.72f, 0.36f, 1.0f);
                        renderer_draw_circle(cx, plat.y + 2.0f, 2.0f, 1.0f, 0.92f, 0.60f, 1.0f);
                        break;
                    }
                    case PlatformType::Breakable: {
                        if (plat.breakTimer >= 0.0f) {
                            // Fuse burning: the platform visibly cracks, crumbles and sheds
                            // glowing embers instead of flashing a flat red overlay.
                            float progress = clamp01(1.0f - plat.breakTimer / BREAKABLE_FUSE_TIME);
                            int stage = (int)(progress * 3.0f);
                            if (stage > 2) stage = 2;

                            renderer_draw_rect(plat.x, plat.y, plat.width, scaffoldHeight,
                                               1.0f, 0.4f, 0.15f, 0.03f + 0.06f * progress);

                            float jitter = 0.5f + 1.8f * progress;
                            float jx = std::sin(elapsedTime * (55.0f + 35.0f * progress) + plat.x * 0.1f) * jitter;
                            float jy = std::cos(elapsedTime * (47.0f + 30.0f * progress) + plat.y * 0.13f) * jitter * 0.5f;

                            tile_draw_platform(breakTextures[stage], plat.x + jx, plat.y + jy,
                                               plat.width, plat.height, TILE_SCALE);

                            // Pixel debris and embers tumbling off the failing scaffold.
                            int debrisCount = 4 + stage * 4;
                            for (int d = 0; d < debrisCount; d++) {
                                float h1 = std::sin((float)d * 12.9898f + plat.x * 0.013f) * 43758.5453f;
                                h1 = h1 - std::floor(h1);
                                float h2 = std::sin((float)d * 78.233f + plat.y * 0.017f) * 24634.6345f;
                                h2 = h2 - std::floor(h2);
                                float fall = std::fmod(elapsedTime * (70.0f + 90.0f * h2) + h1 * 150.0f, 150.0f);
                                float px = plat.x + h1 * plat.width + std::sin(elapsedTime * 9.0f + (float)d) * 3.0f;
                                float py = plat.y - 6.0f + h2 * (scaffoldHeight - 10.0f) + fall;
                                float life = 1.0f - fall / 150.0f;
                                if (d % 3 == 0) {
                                    renderer_draw_rect(px, py, 4.0f, 4.0f, 1.0f, 0.72f, 0.30f, 0.9f * life);
                                } else if (d % 3 == 1) {
                                    renderer_draw_rect(px, py, 2.0f, 2.0f, 0.50f, 0.55f, 0.68f, 0.85f * life);
                                } else {
                                    renderer_draw_rect(px, py, 2.0f, 2.0f, 1.0f, 0.42f, 0.20f, 0.9f * life);
                                }
                            }
                        } else {
                            tile_draw_platform(tileTexture, plat.x, plat.y, plat.width, plat.height, TILE_SCALE);
                        }
                        break;
                    }
                    case PlatformType::Spikes: {
                        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 6.0f);
                        renderer_draw_rect(plat.x, plat.y - 3.0f, plat.width, 8.0f,
                                           1.0f, 0.35f, 0.15f, 0.10f + 0.10f * pulse);
                        tile_draw_spike_platform(spikeTexture, plat.x, plat.y, plat.width, TILE_SCALE);
                        break;
                    }
                    case PlatformType::Popup: {
                        float reveal = plat.popupReveal();
                        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 9.0f);
                        bool warn = reveal <= 0.001f && plat.popupWarn();

                        // See-through ghost scaffold: the background shows through it.
                        if (reveal <= 0.001f) {
                            // Pushed in: just a faint see-through silhouette in the slot.
                            tile_draw_platform_pop(tileTexture, plat.x, plat.y, plat.width, TILE_SCALE,
                                                   1.0f, 0.16f + 0.08f * pulse);
                        } else {
                            float drawReveal = reveal > 1.0f ? 1.0f : reveal;
                            float overshoot = reveal > 1.0f ? (reveal - 1.0f) * 16.0f : 0.0f;
                            float drawY = plat.y - overshoot;
                            float alpha = 0.62f;
                            if (drawReveal < 1.0f) alpha = 0.62f * (0.5f + 0.5f * drawReveal);
                            tile_draw_platform_pop(tileTexture, plat.x, drawY, plat.width, TILE_SCALE,
                                                   drawReveal, alpha);
                            if (drawReveal < 1.0f) {
                                // Hot edge on the sliding end while extending/retracting.
                                float edgeY = drawY + scaffoldHeight * drawReveal;
                                renderer_draw_rect(plat.x, edgeY - 2.0f, plat.width, 4.0f,
                                                   0.55f, 0.40f, 1.0f, 0.85f);
                                renderer_draw_rect(plat.x, edgeY - 0.5f, plat.width, 1.5f,
                                                   0.90f, 0.85f, 1.0f, 0.95f);
                            } else {
                                // Violet top trim marks it as a retractable ghost platform.
                                renderer_draw_rect(plat.x, drawY, plat.width, 2.0f,
                                                   0.62f, 0.45f, 1.0f, 0.75f + 0.2f * pulse);
                            }
                        }

                        // Recessed slot at the platform's top edge: dark plate with
                        // a dashed track that glows when the platform is about to pop.
                        renderer_draw_rect(plat.x - 2.0f, plat.y, plat.width + 4.0f, 8.0f,
                                           0.05f, 0.06f, 0.09f, 0.95f);
                        renderer_draw_rect(plat.x, plat.y + 2.0f, plat.width, 4.0f,
                                           0.20f, 0.24f, 0.32f, 1.0f);
                        float dR = warn ? 0.85f : 0.48f;
                        float dG = warn ? 0.90f : 0.38f;
                        float dB = warn ? 1.00f : 0.88f;
                        float dA = warn ? (0.45f + 0.55f * pulse) : 0.7f;
                        for (float dx = 4.0f; dx < plat.width - 8.0f; dx += 16.0f) {
                            renderer_draw_rect(plat.x + dx, plat.y + 3.0f, 8.0f, 2.0f, dR, dG, dB, dA);
                        }
                        break;
                    }
                }
            }

            // Checkpoint terminals sitting on their platforms.
            for (const Checkpoint& cp : checkpoints.checkpoints) {
                if (cp.active) {
                    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 7.0f);
                    float screenX = cp.x + 3.0f * CP_SCALE - 4.0f;
                    float screenY = cp.y + 5.0f * CP_SCALE - 4.0f;
                    renderer_draw_rect(screenX, screenY, 10.0f * CP_SCALE + 8.0f, 7.0f * CP_SCALE + 8.0f,
                                       0.35f, 1.0f, 0.6f, 0.06f + 0.08f * pulse);
                }
                const SpriteTexture& cpTex = checkpoint_sprites_get_frame(checkpointSprites, cp.active, elapsedTime);
                sprite_draw(cpTex, cp.x, cp.y, CP_SCALE, false);

                if (cp.activateFlash > 0.0f) {
                    float fp = 1.0f - clamp01(cp.activateFlash / 0.3f);
                    int ff = (int)(fp * 3.0f);
                    if (ff > 2) ff = 2;
                    float fs = 2.2f + 1.4f * fp;
                    float fsize = 16.0f * fs;
                    float fcx = cp.x + cp.width * 0.5f;
                    float fcy = cp.y + 6.0f * CP_SCALE;
                    sprite_draw(blasts.hit[ff], fcx - fsize * 0.5f, fcy - fsize * 0.5f, fs);
                }
            }

            // Platform being printed: appears bottom-up under the nozzle with
            // an ink beam connecting it to the print head.
            if (printer.hasPendingPlatform && phase == GamePhase::Playing) {
                const Platform& pp = printer.pendingPlatform;
                float nozzleY = cameraY + PRINTER_NOZZLE_OFFSET_Y;

                const SpriteTexture& pendingTexture =
                    (pp.type == PlatformType::Spikes) ? spikeTexture : tileTexture;
                tile_draw_platform_partial(pendingTexture, pp.x, pp.y, pp.width, pp.height,
                                           TILE_SCALE, printer.printProgress);

                float pendingVisualHeight = (float)pendingTexture.height * TILE_SCALE;
                float sliceTop = pp.y + pendingVisualHeight * (1.0f - printer.printProgress);
                if (sliceTop > nozzleY) {
                    float beamLen = sliceTop - nozzleY;
                    renderer_draw_rect(printer.x - 2.5f, nozzleY, 5.0f, beamLen,
                                       0.35f, 0.9f, 1.0f, 0.35f);
                    renderer_draw_rect(printer.x - 1.0f, nozzleY, 2.0f, beamLen,
                                       0.85f, 1.0f, 1.0f, 0.85f);
                }

                // Hot material glow along the growing edge.
                renderer_draw_rect(pp.x, sliceTop - 2.0f, pp.width, 4.0f,
                                   0.5f, 1.0f, 1.0f, 0.8f);
                renderer_draw_rect(pp.x, sliceTop - 1.0f, pp.width, 2.0f,
                                   0.9f, 1.0f, 1.0f, 0.95f);
            }

            // Riveted gantry guide spanning the top of the screen.
            float gantryDrawSize = printerSprites.gantryTileWidth * GANTRY_SCALE;
            for (int i = 0; i < 23; i++) {
                sprite_draw(printerSprites.gantryTile, (float)i * gantryDrawSize, cameraY,
                            GANTRY_SCALE, false);
            }

            const bool showingPrinterBoss = (boss.type == BossType::PrinterCore);
            const bool printerCoreActive = phase == GamePhase::BossFight && showingPrinterBoss &&
                                           boss.weakPointExposed;

            if (phase == GamePhase::Playing || showingPrinterBoss) {
                // Print head carriage, pinned near the top of the screen, sweeping across it.
                float printerDrawY = cameraY + PRINTER_HEAD_TOP_OFFSET + std::sin(printer.bobTime) * 2.0f;
                float headDrawW = printerSprites.headWidth * HEAD_SCALE;
                float headDrawX = printer.x - headDrawW * 0.5f;
                sprite_draw(printerSprites.head, headDrawX, printerDrawY, HEAD_SCALE, false);

                // Boss core set into the carriage face.
                float coreSize = printerSprites.coreSize * CORE_SCALE;
                float coreX = printer.x - coreSize * 0.5f;
                float coreY = printerDrawY + (CORE_CENTER_OFFSET - coreSize * 0.5f);

                BossCoreFrame coreFrame = BossCoreFrame::Closed;
                if (printerCoreActive) {
                    coreFrame = boss.hitFlashTimer > 0.0f ? BossCoreFrame::Hit
                                                           : BossCoreFrame::Exposed;
                    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 8.0f);
                    renderer_draw_circle(boss.x, boss.y, 30.0f + pulse * 4.0f,
                                         1.0f, 0.45f, 0.1f, 0.22f);
                    renderer_draw_circle(boss.x, boss.y, 20.0f, 1.0f, 0.7f, 0.2f, 0.18f);
                }

                sprite_draw(printerSprites.core[(int)coreFrame], coreX, coreY, CORE_SCALE, false);

                if (printerCoreActive) {
                    // Damage cracks radiate out from the core as health drops.
                    float healthFraction = (float)boss.health / (float)boss.maxHealth;
                    int cracks = (int)((1.0f - healthFraction) * 7.0f);
                    for (int i = 0; i < cracks; i++) {
                        float angle = (float)i * 1.9f + 0.4f;
                        for (int step = 0; step < 2; step++) {
                            float dist = step == 0 ? 14.0f : 21.0f;
                            renderer_draw_rect(boss.x + std::cos(angle) * dist - 1.5f,
                                               boss.y + std::sin(angle) * dist - 1.5f,
                                               3.0f, 3.0f, 0.08f, 0.06f, 0.1f, 0.85f);
                        }
                    }
                } else if (phase == GamePhase::BossFight && showingPrinterBoss &&
                           boss.state == BossState::CoreReloading) {
                    // Reload progress bar under the core.
                    float reloadProgress = boss.stateDuration > 0.0f
                                               ? clamp01(boss.stateTimer / boss.stateDuration)
                                               : 0.0f;
                    renderer_draw_rect(printer.x - 32.0f, coreY + coreSize + 4.0f, 64.0f, 6.0f,
                                       0.08f, 0.08f, 0.12f, 0.9f);
                    renderer_draw_rect(printer.x - 30.0f, coreY + coreSize + 6.0f,
                                       60.0f * reloadProgress, 2.0f, 1.0f, 0.6f, 0.2f, 1.0f);
                }
            } else if (phase == GamePhase::BossFight) {
                boss_draw(boss);
            }

            if (phase == GamePhase::BossFight) {
                boss_draw_fx(boss);
                boss_draw_shots(boss);
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets.bullets[i].active) continue;
                const Bullet& bullet = bullets.bullets[i];

                float speed = std::sqrt(bullet.velocityX * bullet.velocityX +
                                        bullet.velocityY * bullet.velocityY);
                float dirX = speed > 0.001f ? bullet.velocityX / speed : 1.0f;
                float dirY = speed > 0.001f ? bullet.velocityY / speed : 0.0f;
                float angle = std::atan2(dirY, dirX);

                switch (bullet.upgrade) {
                    case BulletUpgrade::Spread:
                        renderer_draw_line(bullet.x - dirX * 14.0f, bullet.y - dirY * 14.0f,
                                           bullet.x, bullet.y, 3.0f, 0.55f, 0.8f, 1.0f, 0.35f);
                        sprite_draw_rotated(bulletSprites.spread, bullet.x, bullet.y, 2.0f, angle, false);
                        break;
                    case BulletUpgrade::Piercing:
                        renderer_draw_line(bullet.x - dirX * 20.0f, bullet.y - dirY * 20.0f,
                                           bullet.x, bullet.y, 4.0f, 0.3f, 1.0f, 0.9f, 0.38f);
                        renderer_draw_line(bullet.x - dirX * 10.0f, bullet.y - dirY * 10.0f,
                                           bullet.x, bullet.y, 2.0f, 0.85f, 1.0f, 0.98f, 0.55f);
                        sprite_draw_rotated(bulletSprites.piercing, bullet.x, bullet.y, 2.0f, angle, false);
                        break;
                    case BulletUpgrade::Bouncing: {
                        renderer_draw_line(bullet.x - dirX * 12.0f, bullet.y - dirY * 12.0f,
                                           bullet.x, bullet.y, 3.0f, 0.4f, 1.0f, 0.45f, 0.35f);
                        sprite_draw_rotated(bulletSprites.bouncing, bullet.x, bullet.y, 2.0f,
                                            elapsedTime * 10.0f, false);
                        if (bullet.fxTimer > 0.0f) {
                            float ft = clamp01(bullet.fxTimer / 0.14f);
                            float fs = 8.0f + 14.0f * (1.0f - ft);
                            renderer_draw_rect(bullet.x - fs * 0.5f, bullet.y - fs * 0.5f, fs, fs,
                                               0.7f, 1.0f, 0.75f, 0.7f * ft);
                            renderer_draw_rect(bullet.x - fs * 0.25f, bullet.y - fs * 0.25f, fs * 0.5f, fs * 0.5f,
                                               1.0f, 1.0f, 0.9f, ft);
                        }
                        break;
                    }
                    case BulletUpgrade::Explosive: {
                        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 18.0f);
                        renderer_draw_line(bullet.x - dirX * 14.0f, bullet.y - dirY * 14.0f,
                                           bullet.x, bullet.y, 4.0f, 1.0f, 0.55f, 0.18f, 0.40f);
                        renderer_draw_rect(bullet.x - 12.0f - pulse * 2.0f, bullet.y - 12.0f - pulse * 2.0f,
                                           24.0f + pulse * 4.0f, 24.0f + pulse * 4.0f,
                                           1.0f, 0.55f, 0.15f, 0.12f);
                        sprite_draw_rotated(bulletSprites.explosive, bullet.x, bullet.y,
                                            2.2f + 0.25f * pulse, angle, false);
                        break;
                    }
                    default:
                        renderer_draw_line(bullet.x - dirX * 10.0f, bullet.y - dirY * 10.0f,
                                           bullet.x, bullet.y, 3.0f, 1.0f, 0.85f, 0.35f, 0.35f);
                        sprite_draw_rotated(bulletSprites.basic, bullet.x, bullet.y, 2.0f, angle, false);
                        break;
                }
            }

            // Pixel-art laser beam (LASER BEAM upgrade) drawn as chunky blocks.
            if (laser.active) {
                float ldx = laser.endX - laser.startX;
                float ldy = laser.endY - laser.startY;
                float llen = std::sqrt(ldx * ldx + ldy * ldy);
                if (llen > 1.0f) {
                    float ux = ldx / llen;
                    float uy = ldy / llen;
                    float nx = -uy;
                    float ny = ux;
                    float flicker = 0.75f + 0.25f * std::sin(elapsedTime * 60.0f);
                    // Outer translucent sheath.
                    renderer_draw_line(laser.startX, laser.startY, laser.endX, laser.endY,
                                       14.0f * flicker, 0.25f, 0.85f, 1.0f, 0.28f);
                    renderer_draw_line(laser.startX, laser.startY, laser.endX, laser.endY,
                                       8.0f, 0.45f, 0.98f, 1.0f, 0.70f);
                    // Stepped pixel blocks along the beam.
                    int steps = (int)(llen / 10.0f) + 1;
                    for (int i = 0; i <= steps; i++) {
                        float dist = (float)i * 10.0f;
                        if (dist > llen) dist = llen;
                        float bx = laser.startX + ux * dist;
                        float by = laser.startY + uy * dist;
                        float wave = (i & 1) ? 1.0f : -1.0f;
                        float wobble = std::sin(elapsedTime * 45.0f + (float)i * 1.9f) * 1.5f;
                        renderer_draw_rect(std::floor(bx / 2.0f) * 2.0f - 4.0f,
                                           std::floor(by / 2.0f) * 2.0f - 4.0f,
                                           8.0f, 8.0f, 0.45f, 0.98f, 1.0f, 0.55f);
                        renderer_draw_rect(std::floor(bx / 2.0f) * 2.0f - 2.0f,
                                           std::floor(by / 2.0f) * 2.0f - 2.0f,
                                           4.0f, 4.0f, 1.0f, 1.0f, 1.0f, 0.95f);
                        if ((i % 3) == 0) {
                            float ox = bx + nx * wave * (2.5f + std::fabs(wobble));
                            float oy = by + ny * wave * (2.5f + std::fabs(wobble));
                            renderer_draw_rect(ox - 1.0f, oy - 1.0f, 2.0f, 2.0f, 0.75f, 1.0f, 1.0f, 0.85f);
                        }
                    }
                    // Muzzle burst and impact splash.
                    renderer_draw_rect(laser.startX - 6.0f, laser.startY - 6.0f, 12.0f, 12.0f,
                                       0.65f, 1.0f, 1.0f, 0.55f * flicker);
                    renderer_draw_rect(laser.startX - 3.0f, laser.startY - 3.0f, 6.0f, 6.0f,
                                       1.0f, 1.0f, 1.0f, 0.95f);
                    float is = 7.0f + 5.0f * flicker;
                    renderer_draw_rect(laser.endX - is, laser.endY - is, is * 2.0f, is * 2.0f,
                                       0.45f, 0.98f, 1.0f, 0.40f);
                    renderer_draw_rect(laser.endX - is * 0.5f, laser.endY - is * 0.5f,
                                       is, is, 1.0f, 1.0f, 0.95f, 0.90f);
                }
            }

            // Chain lightning bolts (ARC TASER upgrade).
            for (int i = 0; i < ARC_MAX_TARGETS; i++) {
                if (arcBolts[i].timer > 0.0f) {
                    draw_pixel_lightning(arcBolts[i], elapsedTime);
                }
            }

            for (const Explosion& explosion : explosions.explosions) {
                float progress = clamp01(1.0f - explosion.timer / explosion.duration);
                int frameIndex = (int)(progress * 5.0f);
                if (frameIndex > 4) frameIndex = 4;
                float blastScale = (explosion.maxRadius * 2.0f / 24.0f) * (0.5f + 0.55f * progress);
                float blastSize = 24.0f * blastScale;
                renderer_draw_circle(explosion.x, explosion.y, explosion.maxRadius * (0.3f + 0.5f * progress),
                                     1.0f, 0.55f, 0.2f, 0.18f * (1.0f - progress));
                sprite_draw(blasts.explosion[frameIndex], explosion.x - blastSize * 0.5f,
                            explosion.y - blastSize * 0.5f, blastScale);
            }

            // Shared pixel particles (sparks, embers, smoke, debris).
            for (int i = 0; i < MAX_PIXEL_PARTICLES; i++) {
                const PixelParticle& part = particles.particles[i];
                if (part.life <= 0.0f || part.maxLife <= 0.0f) continue;
                float a = clamp01(part.life / part.maxLife);
                float s = std::floor(part.size * (0.45f + 0.55f * a) + 0.5f);
                if (s < 1.0f) s = 1.0f;
                renderer_draw_rect(part.x - s * 0.5f, part.y - s * 0.5f, s, s,
                                   part.r, part.g, part.b, a);
                if (s >= 4.0f) {
                    renderer_draw_rect(part.x - s * 0.25f, part.y - s * 0.25f, s * 0.5f, s * 0.5f,
                                       1.0f, 1.0f, 1.0f, 0.8f * a);
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!enemyBullets.bullets[i].active) continue;
                const Bullet& bullet = enemyBullets.bullets[i];
                float espeed = std::sqrt(bullet.velocityX * bullet.velocityX +
                                         bullet.velocityY * bullet.velocityY);
                if (espeed > 0.001f) {
                    float ex = bullet.velocityX / espeed;
                    float ey = bullet.velocityY / espeed;
                    renderer_draw_line(bullet.x - ex * 14.0f, bullet.y - ey * 14.0f,
                                       bullet.x, bullet.y, 3.0f, 0.9f, 0.2f, 0.9f, 0.35f);
                }
                renderer_draw_rect(bullet.x - 9.0f, bullet.y - 9.0f, 18.0f, 18.0f,
                                   0.9f, 0.2f, 0.9f, 0.12f);
                sprite_draw_rotated(bulletSprites.enemyOrb, bullet.x, bullet.y, 2.0f,
                                    elapsedTime * 4.0f + bullet.x * 0.02f, false);
            }

            for (int i = 0; i < MAX_GRENADES; i++) {
                if (!grenades.grenades[i].active) continue;
                const Grenade& grenade = grenades.grenades[i];
                if (grenade.sticky) {
                    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 14.0f);
                    renderer_draw_rect(grenade.x - 14.0f, grenade.y - 14.0f, 28.0f, 28.0f,
                                       1.0f, 0.75f, 0.2f, 0.15f + 0.15f * pulse);
                    sprite_draw(bulletSprites.grenade, grenade.x - 12.0f, grenade.y - 12.0f, 2.0f);
                    renderer_draw_rect(grenade.x - 3.0f, grenade.y - 3.0f, 6.0f, 6.0f,
                                       1.0f, 0.95f, 0.5f, 0.5f + 0.5f * pulse);
                } else {
                    renderer_draw_rect(grenade.x - 14.0f, grenade.y - 14.0f, 28.0f, 28.0f,
                                       0.4f, 0.95f, 0.5f, 0.14f);
                    sprite_draw(bulletSprites.grenade, grenade.x - 12.0f, grenade.y - 12.0f, 2.0f);
                }
            }

            // Dropships descending from space above the climb.
            dropship_draw(ships, elapsedTime, dropshipFriendTexture, dropshipFoeTexture);

            // One-time-use drops resting in the world.
            pickup_draw(pickups, elapsedTime, upgradeIcons);

            for (int i = 0; i < MAX_ENEMIES; i++) {
                const Enemy& enemy = enemies.enemies[i];
                if (!enemy.active) continue;

                float enemySpriteSize = ENEMY_SPRITE_SIZE * ENEMY_SPRITE_SCALE;

                if (enemy.type == EnemyType::Centipede) {
                    if (enemy.isBeingPrinted || !enemy.segmentsReady) {
                        // While being printed only the head hangs at the nozzle.
                        float drawX = enemy.x + enemy.width * 0.5f - enemySpriteSize * 0.5f;
                        float drawY = enemy.y + (enemy.height - enemySpriteSize) * 0.5f;
                        sprite_draw_partial_vertical(centipedeHeadTexture, drawX, drawY,
                                                     ENEMY_SPRITE_SCALE, enemy.printProgress);
                        float scanY = drawY + enemySpriteSize * enemy.printProgress;
                        renderer_draw_rect(drawX, scanY - 2.0f, enemySpriteSize, 3.0f, 0.5f, 1.0f, 1.0f, 0.9f);
                        renderer_draw_rect(drawX, scanY - 1.0f, enemySpriteSize, 1.0f, 0.9f, 1.0f, 1.0f, 0.95f);
                        continue;
                    }

                    int rear = -1;
                    for (int seg = enemy.segmentCount - 1; seg >= 0; seg--) {
                        if (enemy.segAlive[seg]) { rear = seg; break; }
                    }
                    if (rear < 0) continue;

                    // Draw from the thruster tail forward so the head sits on top.
                    for (int seg = rear; seg >= 0; seg--) {
                        if (!enemy.segAlive[seg]) continue;
                        float dirX = 0.0f;
                        float dirY = 0.0f;
                        if (seg == 0) {
                            int ahead = -1;
                            for (int k = 1; k < enemy.segmentCount; k++) {
                                if (enemy.segAlive[k]) { ahead = k; break; }
                            }
                            dirX = enemy.velocityX >= 0.0f ? 1.0f : -1.0f;
                            if (ahead >= 0) {
                                dirX = enemy.segX[0] - enemy.segX[ahead];
                                dirY = enemy.segY[0] - enemy.segY[ahead];
                            }
                        } else {
                            int ahead = -1;
                            for (int k = seg - 1; k >= 0; k--) {
                                if (enemy.segAlive[k]) { ahead = k; break; }
                            }
                            if (ahead < 0) continue;
                            dirX = enemy.segX[ahead] - enemy.segX[seg];
                            dirY = enemy.segY[ahead] - enemy.segY[seg];
                        }
                        if (dirX == 0.0f && dirY == 0.0f) dirX = enemy.velocityX >= 0.0f ? 1.0f : -1.0f;

                        bool flip = dirX < 0.0f;
                        float angle = flip ? std::atan2(-dirY, -dirX) : std::atan2(dirY, dirX);
                        const SpriteTexture* partTexture = &centipedeBodyTexture;
                        if (seg == 0) partTexture = &centipedeHeadTexture;
                        else if (seg == rear) partTexture = &centipedeTailTexture;
                        sprite_draw_rotated(*partTexture, enemy.segX[seg], enemy.segY[seg],
                                            ENEMY_SPRITE_SCALE, angle, flip);
                    }

                    if (enemy.hitFlashTimer > 0.0f) {
                        float hitProgress = clamp01(1.0f - enemy.hitFlashTimer / 0.15f);
                        int hitFrame = (int)(hitProgress * 3.0f);
                        if (hitFrame > 2) hitFrame = 2;
                        float hitScale = 1.7f + 0.9f * hitProgress;
                        float hitSize = 16.0f * hitScale;
                        sprite_draw(blasts.hit[hitFrame], enemy.hitFlashX - hitSize * 0.5f,
                                    enemy.hitFlashY - hitSize * 0.5f, hitScale);
                    }
                    continue;
                }

                const SpriteTexture* enemyTexture = nullptr;
                switch (enemy.type) {
                    case EnemyType::Walker: enemyTexture = &walkerTexture; break;
                    case EnemyType::Flyer:  enemyTexture = &flyerTexture;  break;
                    case EnemyType::Turret: enemyTexture = &turretTexture; break;
                    case EnemyType::Centipede: enemyTexture = &centipedeHeadTexture; break;
                    case EnemyType::Humanoid: enemyTexture = &humanoidFoe.frames[0]; break;
                    case EnemyType::Charger: enemyTexture = &chargerTexture; break;
                    case EnemyType::Bomber:  enemyTexture = &bomberTexture;  break;
                    case EnemyType::Warden:  enemyTexture = &wardenTexture;  break;
                }

                // Humanoids animate: 4-frame run cycle on the ground, a stride
                // pose in the air, and a standing/waving frame when still.
                if (enemy.type == EnemyType::Humanoid) {
                    const HumanoidSprites& hs = enemy.friendly
                                                    ? humanoidFriend
                                                    : (enemy.cyborg ? humanoidCyborg : humanoidFoe);
                    int frameIndex;
                    if (!enemy.onGround) {
                        frameIndex = 1;
                    } else if (std::fabs(enemy.velocityX) > 1.0f) {
                        frameIndex = (int)(enemy.bobTime * 10.0f) & 3;
                    } else {
                        frameIndex = 4;
                    }
                    enemyTexture = &hs.frames[frameIndex];
                }

                float drawX = enemy.x + enemy.width * 0.5f - enemySpriteSize * 0.5f;
                float drawY = enemy.y;
                if (enemy.type == EnemyType::Flyer || enemy.type == EnemyType::Bomber ||
                    enemy.type == EnemyType::Warden) {
                    drawY = enemy.y + (enemy.height - enemySpriteSize) * 0.5f;
                } else {
                    drawY = enemy.y + enemy.height - enemySpriteSize;
                }
                if (enemy.type == EnemyType::Humanoid && enemy.onGround) {
                    if (std::fabs(enemy.velocityX) > 1.0f) {
                        drawY -= std::fabs(std::sin(enemy.bobTime * 10.0f)) * 2.0f; // footfall bounce
                    }
                }

                if (enemy.isBeingPrinted) {
                    // Row-by-row cascade reveal while hanging at the printer head.
                    sprite_draw_partial_vertical(*enemyTexture, drawX, drawY, ENEMY_SPRITE_SCALE, enemy.printProgress);
                    float scanY = drawY + enemySpriteSize * enemy.printProgress;
                    float scanW = enemySpriteSize;
                    renderer_draw_rect(drawX, scanY - 2.0f, scanW, 3.0f, 0.5f, 1.0f, 1.0f, 0.9f);
                    renderer_draw_rect(drawX, scanY - 1.0f, scanW, 1.0f, 0.9f, 1.0f, 1.0f, 0.95f);
                    continue;
                }

                bool flipSprite = enemy.type == EnemyType::Humanoid
                                      ? enemy.facingX < 0.0f
                                      : enemy.velocityX < 0.0f;
                // Warden energy shield: pulsing cyan bubble with orbiting pixel studs.
                if (enemy.type == EnemyType::Warden && enemy.shield > 0) {
                    float cx = enemy.x + enemy.width * 0.5f;
                    float cy = enemy.y + enemy.height * 0.5f;
                    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 6.0f + enemy.x * 0.05f);
                    renderer_draw_circle(cx, cy, 33.0f + pulse * 3.0f, 0.3f, 0.9f, 1.0f, 0.16f + 0.08f * pulse);
                    renderer_draw_circle(cx, cy, 33.0f + pulse * 3.0f, 0.5f, 1.0f, 1.0f, 0.35f);
                    for (int k = 0; k < 8; k++) {
                        float ang = elapsedTime * 1.4f + (float)k * 0.785398f;
                        float sx = cx + std::cos(ang) * (31.0f + pulse * 2.0f);
                        float sy = cy + std::sin(ang) * (31.0f + pulse * 2.0f);
                        renderer_draw_rect(sx - 2.0f, sy - 2.0f, 4.0f, 4.0f, 0.7f, 1.0f, 1.0f, 0.9f);
                    }
                }

                sprite_draw(*enemyTexture, drawX, drawY, ENEMY_SPRITE_SCALE, flipSprite);

                // Friendly settlers get a little pixel heart floating overhead.
                if (enemy.type == EnemyType::Humanoid && enemy.friendly) {
                    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 4.0f + enemy.x * 0.05f);
                    float gx = enemy.x + enemy.width * 0.5f;
                    float gy = drawY - 8.0f - pulse * 2.5f;
                    renderer_draw_circle(gx, gy + 4.0f, 9.0f + pulse * 2.0f, 1.0f, 0.45f, 0.55f, 0.12f);
                    static const int heartShape[4][5] = {
                        { 1, 0, 1, 0, 1 },
                        { 1, 1, 1, 1, 1 },
                        { 0, 1, 1, 1, 0 },
                        { 0, 0, 1, 0, 0 },
                    };
                    for (int ry = 0; ry < 4; ry++) {
                        for (int rx = 0; rx < 5; rx++) {
                            if (!heartShape[ry][rx]) continue;
                            renderer_draw_rect(gx - 5.0f + rx * 2.0f, gy + ry * 2.0f, 2.0f, 2.0f,
                                               1.0f, 0.34f, 0.46f, 0.95f);
                        }
                    }
                }

                // Pixel-art impact spark instead of a flat white box on hit.
                if (enemy.hitFlashTimer > 0.0f) {
                    float hitProgress = clamp01(1.0f - enemy.hitFlashTimer / 0.15f);
                    int hitFrame = (int)(hitProgress * 3.0f);
                    if (hitFrame > 2) hitFrame = 2;
                    float hitScale = 1.7f + 0.9f * hitProgress;
                    float hitSize = 16.0f * hitScale;
                    float hitX = enemy.x + enemy.width * 0.5f;
                    float hitY = enemy.y + enemy.height * 0.5f;
                    sprite_draw(blasts.hit[hitFrame], hitX - hitSize * 0.5f, hitY - hitSize * 0.5f, hitScale);
                }
            }

            // Stomp impact burst: expanding ring + radiating sparks at the feet.
            if (stompFlashTimer > 0.0f) {
                float u = 1.0f - clamp01(stompFlashTimer / STOMP_FLASH_DURATION);
                float radius = 7.0f + 24.0f * u;
                float alpha = 1.0f - u;
                renderer_draw_circle(stompFlashX, stompFlashY, radius, 1.0f, 0.95f, 0.6f, 0.30f * alpha);
                for (int k = 0; k < 8; k++) {
                    float ang = (float)k * 0.785398f + 0.3f;
                    float r0 = radius * 0.5f;
                    renderer_draw_line(stompFlashX + std::cos(ang) * r0,
                                       stompFlashY + std::sin(ang) * r0,
                                       stompFlashX + std::cos(ang) * radius,
                                       stompFlashY + std::sin(ang) * radius,
                                       3.0f, 1.0f, 0.92f, 0.55f, 0.95f * alpha);
                }
            }

            PlayerAnim anim = pick_animation(player);
            const SpriteTexture& frame = player_sprites_get_frame(sprites, anim, player.animTime);

            float spriteDrawWidth = sprites.spriteWidth * SPRITE_SCALE;
            float spriteDrawHeight = sprites.spriteHeight * SPRITE_SCALE;
            float spriteX = player.x + player.width * 0.5f - spriteDrawWidth * 0.5f;
            float spriteY = player.y + player.height - spriteDrawHeight;

            // Airborne: tuck into a curled pose and do a front flip (clockwise
            // when facing right, counter-clockwise when facing left).
            bool tuckForm = (anim == PlayerAnim::Jump || anim == PlayerAnim::Fall) &&
                            !player.isLedgeGrabbing && !player.isRolling;
            float tuckCenterX = player.x + player.width * 0.5f;
            float tuckCenterY = player.y + player.height * 0.5f;
            float flipU = clamp01(playerAirTime / 0.58f);
            flipU = 1.0f - (1.0f - flipU) * (1.0f - flipU); // ease-out spin
            float flipAngle = (player.facingLeft ? -1.0f : 1.0f) * 6.2831853f * flipU;

            if (tuckForm) {
                sprite_draw_rotated(sprites.tuck, tuckCenterX, tuckCenterY, SPRITE_SCALE,
                                    flipAngle, player.facingLeft);
            } else {
                sprite_draw(frame, spriteX, spriteY, SPRITE_SCALE, player.facingLeft);
            }

            // Plasma whip-sword: animated idle sway on the back hand, or a
            // sweeping whip slash toward the aim direction while attacking.
            float handX = tuckForm ? tuckCenterX
                                   : spriteX + (player.facingLeft ? (24.0f - 3.5f) : 3.5f) * SPRITE_SCALE;
            float handY = tuckForm ? tuckCenterY : spriteY + 13.0f * SPRITE_SCALE;
            if (whipSwingTimer > 0.0f) {
                float u = 1.0f - clamp01(whipSwingTimer / WHIP_SWING_DURATION);
                float baseAngle = std::atan2(whipAimDirY, whipAimDirX);
                float sweep = 1.0f - (1.0f - u) * (1.0f - u); // ease-out swing
                float angle = baseAngle - 1.15f + 2.3f * sweep;
                float dirX = std::cos(angle);
                float dirY = std::sin(angle);

                float ext = clamp01(u / 0.22f);
                ext = 1.0f - (1.0f - ext) * (1.0f - ext);
                float retract = u < 0.62f ? 1.0f : 1.0f - 0.60f * ((u - 0.62f) / 0.38f);
                float wLength = (WHIP_RANGE + 34.0f) * ext * retract;
                float alpha = u > 0.78f ? clamp01(1.0f - (u - 0.78f) / 0.22f) : 1.0f;

                // Wide crescent slash trail behind the moving lash.
                float arcR = (WHIP_RANGE + 12.0f) * ext;
                float arcStart = baseAngle - 1.15f;
                float arcSpan = (angle - arcStart) * 0.9f;
                if (arcSpan > 0.05f && alpha > 0.05f) {
                    for (int pass = 0; pass < 2; pass++) {
                        const int ARC_SEGS = 10;
                        float prevArcX = 0.0f;
                        float prevArcY = 0.0f;
                        for (int i = 0; i <= ARC_SEGS; i++) {
                            float tt = (float)i / (float)ARC_SEGS;
                            float aa = arcStart + arcSpan * tt;
                            float radius = arcR * (0.72f + 0.28f * tt);
                            float ax = handX + std::cos(aa) * radius;
                            float ay = handY + std::sin(aa) * radius;
                            if (i > 0) {
                                if (pass == 0) {
                                    renderer_draw_line(prevArcX, prevArcY, ax, ay, 7.0f,
                                                       0.92f, 0.25f, 0.85f, 0.16f * alpha);
                                } else {
                                    renderer_draw_line(prevArcX, prevArcY, ax, ay, 2.0f,
                                                       1.0f, 0.75f, 0.98f, 0.5f * alpha);
                                }
                            }
                            prevArcX = ax;
                            prevArcY = ay;
                        }
                    }
                }

                draw_whip_strand(handX, handY, dirX, dirY, wLength,
                                 9.0f * (1.0f - 0.35f * u), u * 18.0f, 1.15f, alpha);

                // Sparks flying off the tip of the lash.
                float tipX = handX + dirX * wLength;
                float tipY = handY + dirY * wLength;
                for (int sp = 0; sp < 8; sp++) {
                    float seed = (float)sp * 1.7f;
                    float ang = baseAngle + std::sin(seed * 3.1f + u * 20.0f) * 0.9f;
                    float rad = 6.0f + (float)(sp % 4) * 5.0f + ext * 10.0f;
                    float sx = tipX + std::cos(ang) * rad;
                    float sy = tipY + std::sin(ang) * rad;
                    float size = 2.0f + (float)(sp % 3);
                    renderer_draw_rect(sx - size * 0.5f, sy - size * 0.5f, size, size,
                                       1.0f, 0.7f, 1.0f, 0.85f * alpha);
                }
            } else if (!tuckForm) {
                // The tuck art already includes a coiled whip-sword.
                draw_idle_whip(handX, handY, player.facingLeft, elapsedTime);
            }

            // Muzzle / throw flash on the arm cannon when a gun fires.
            if (fireFlashTimer > 0.0f && activeWeapon != WeaponType::Whip) {
                float t = clamp01(fireFlashTimer / FIRE_FLASH_DURATION);
                float muzzleX;
                float muzzleY;
                if (tuckForm) {
                    float localX = (player.facingLeft ? -20.0f : 20.0f);
                    float localY = 2.0f;
                    float ca = std::cos(flipAngle);
                    float sa = std::sin(flipAngle);
                    muzzleX = tuckCenterX + localX * ca - localY * sa;
                    muzzleY = tuckCenterY + localX * sa + localY * ca;
                } else {
                    muzzleX = spriteX + (player.facingLeft ? (24.0f - 22.5f) : 22.5f) * SPRITE_SCALE;
                    muzzleY = spriteY + 12.5f * SPRITE_SCALE;
                }
                float fr = 1.0f;
                float fg = activeWeapon == WeaponType::Bullet ? 0.9f : 0.55f;
                float fb = activeWeapon == WeaponType::Bullet ? 0.45f : 0.2f;
                float perpX = -fireFlashDirY;
                float perpY = fireFlashDirX;
                // Chunky pixel muzzle burst: core square + four petal blocks.
                float core = std::floor(4.0f + 8.0f * t);
                renderer_draw_rect(muzzleX - core * 0.5f, muzzleY - core * 0.5f, core, core,
                                   1.0f, 1.0f, 0.88f, 0.95f * t);
                float petal = std::floor(3.0f + 5.0f * t);
                for (int k = 0; k < 4; k++) {
                    float ox = (k == 0) ? fireFlashDirX * 11.0f : (k == 1) ? -fireFlashDirX * 6.0f
                              : (k == 2) ? perpX * 8.0f : -perpX * 8.0f;
                    float oy = (k == 0) ? fireFlashDirY * 11.0f : (k == 1) ? -fireFlashDirY * 6.0f
                              : (k == 2) ? perpY * 8.0f : -perpY * 8.0f;
                    float px = std::floor((muzzleX + ox) / 2.0f) * 2.0f;
                    float py = std::floor((muzzleY + oy) / 2.0f) * 2.0f;
                    renderer_draw_rect(px - petal * 0.5f, py - petal * 0.5f, petal, petal,
                                       fr, fg, fb, 0.85f * t);
                }
            }

            // Aegis Shield bubble around the player while a charge is held.
            if (hasShield || shieldFlashTimer > 0.0f) {
                float pcx = player.x + player.width * 0.5f;
                float pcy = player.y + player.height * 0.5f;
                float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 5.0f);
                float a = hasShield ? 1.0f : clamp01(shieldFlashTimer / SHIELD_FLASH_DURATION);
                float radius = hasShield ? 31.0f + pulse * 2.0f : 31.0f + (1.0f - a) * 22.0f;
                renderer_draw_circle(pcx, pcy, radius + 4.0f, 0.4f, 0.8f, 1.0f, 0.10f * a);
                renderer_draw_circle(pcx, pcy, radius, 0.55f, 0.88f, 1.0f, 0.12f * a);
                renderer_draw_circle(pcx, pcy, radius - 2.0f, 0.20f, 0.50f, 0.85f, 0.08f * a);
                for (int k = 0; k < 6; k++) {
                    float ang = elapsedTime * 1.7f + (float)k * 1.0471976f;
                    float nx = pcx + std::cos(ang) * radius;
                    float ny = pcy + std::sin(ang) * radius;
                    renderer_draw_rect(nx - 1.5f, ny - 1.5f, 3.0f, 3.0f, 0.8f, 0.95f, 1.0f, 0.9f * a);
                }
            }

            // Ink Bomb detonation ring.
            if (bombFlashTimer > 0.0f) {
                float u = 1.0f - clamp01(bombFlashTimer / BOMB_FLASH_DURATION);
                float radius = 36.0f + (BOMB_RADIUS - 36.0f) * std::sqrt(u);
                float a = 1.0f - u;
                renderer_draw_circle(bombFlashX, bombFlashY, radius, 1.0f, 0.35f, 0.65f, 0.20f * a);
                for (int k = 0; k < 14; k++) {
                    float ang = (float)k * 0.44879895f + 0.2f;
                    float r0 = radius * 0.86f;
                    renderer_draw_line(bombFlashX + std::cos(ang) * r0, bombFlashY + std::sin(ang) * r0,
                                       bombFlashX + std::cos(ang) * radius, bombFlashY + std::sin(ang) * radius,
                                       4.0f, 1.0f, 0.55f, 0.85f, 0.95f * a);
                }
            }

            // HUD.
            float climbProgress = clamp01((levelStartY - bestPlayerY) / LEVEL_CLIMB_HEIGHT);
            if (phase != GamePhase::Playing) {
                climbProgress = 1.0f;
            }
            draw_hud(playerHealth, level, climbProgress, activeWeapon, activeUpgrade,
                     tempUpgrade, tempShotsLeft, bombCharges, hasShield, credits,
                     boss, phase, width, height);

            // Pickup / ability banner.
            if (pickupBannerTimer > 0.0f) {
                float a = pickupBannerTimer > 0.5f ? 1.0f : pickupBannerTimer / 0.5f;
                draw_centered_text(pickupBanner, (float)width * 0.5f, 112.0f, 2.0f,
                                   1.0f, 0.92f, 0.55f, a);
            }

            if (phase == GamePhase::UpgradeChoice) {
                draw_upgrade_choices(activeUpgrade, upgradeIcons, width, height, elapsedTime);
            } else if (phase == GamePhase::Victory) {
                ending_draw(victoryTime, width, height);
            }

            if (paused) {
                renderer_draw_rect_screen(0.0f, 0.0f, (float)width, (float)height,
                                          0.02f, 0.02f, 0.05f, 0.6f);
                draw_centered_text("PAUSED", (float)width * 0.5f, 430.0f, 4.0f,
                                   1.0f, 1.0f, 1.0f);
                draw_centered_text("P: RESUME   R: RESTART", (float)width * 0.5f, 500.0f, 2.0f,
                                   0.85f, 0.9f, 1.0f);
            }

            if (gameFadeIn > 0.0f) {
                float a = gameFadeIn * gameFadeIn;
                renderer_draw_rect_screen(0.0f, 0.0f, (float)width, (float)height,
                                          0.92f, 0.98f, 1.0f, a);
            }

            platform_swap_buffers(window);
        }

        if (!shouldRestart) break;
    }

    audio_shutdown();
    platform_destroy_window(window);
    return 0;
}
