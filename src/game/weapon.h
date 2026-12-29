#pragma once

enum class WeaponType {
    Bullet,
    Grenade,
    StickyBomb,
    Whip,
    Count, // sentinel for cycling, not a real weapon
};

inline WeaponType weapon_next(WeaponType current) {
    int next = (int)current + 1;
    if (next >= (int)WeaponType::Count) next = 0;
    return (WeaponType)next;
}

inline const char* weapon_name(WeaponType type) {
    switch (type) {
        case WeaponType::Bullet:     return "Bullets";
        case WeaponType::Grenade:    return "Grenade";
        case WeaponType::StickyBomb: return "Sticky Bomb";
        case WeaponType::Whip:       return "Whip";
        default: return "";
    }
}
