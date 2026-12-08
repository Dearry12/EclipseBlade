#pragma once
#include "raylib.h"
#include <cstdint>

enum class AttackKind {
    None,
    Slash1,
    Slash2,
    Slash3,
    UpLauncher,
    DownPlunge,
    OverdriveBurst
};

struct AttackHitbox {
    bool active = false;
    uint32_t attackInstanceId = 0;
    AttackKind kind = AttackKind::None;
    Rectangle rect{0.0f, 0.0f, 0.0f, 0.0f};
    int damage = 0;
    Vector2 knockback{0.0f, 0.0f};
    float hitstop = 0.045f;
};