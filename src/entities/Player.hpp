#pragma once
#include "raylib.h"
#include "../physics/LevelMap.hpp"
#include "../physics/CombatBox.hpp"
#include <vector>
#include <cstdint>

struct Afterimage {
    Rectangle rect;
    float alpha;
};

class Player {
public:
    Rectangle hitbox{120.0f, 500.0f, 26.0f, 38.0f};
    Vector2 velocity{0.0f, 0.0f};
    int facing = 1;

    int maxHP = 100;
    int currentHP = 100;
    int chronoEnergy = 0; // 0 - 100
    float invulnTimer = 0.0f;

    AttackHitbox activeAttack{};
    bool isParrying = false;
    bool isPerfectParryWindow = false;

    void Reset(Vector2 spawnPos);
    void Update(float dt, const LevelMap& map);
    void TakeDamage(int dmg, Vector2 knockback);
    void AddChronoEnergy(int amount);
    void Draw() const;

    Vector2 Center() const {
        return {hitbox.x + hitbox.width * 0.5f, hitbox.y + hitbox.height * 0.5f};
    }

private:
    bool isGrounded = false;
    bool onWallLeft = false;
    bool onWallRight = false;
    bool canDoubleJump = true;
    bool canAirDash = true;

    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    float wallJumpLockTimer = 0.0f;

    bool isDashing = false;
    float dashTimer = 0.0f;
    float dashCooldownTimer = 0.0f;
    float afterimageSpawnTimer = 0.0f;

    // Frame-Data Combat State
    int comboStep = 0; // 0 = None, 1..3 = Ground Slash, 4 = UpLauncher, 5 = Plunge, 6 = Overdrive
    float attackStateTimer = 0.0f;
    float comboResetTimer = 0.0f;
    uint32_t nextAttackId = 1;

    float parryTimer = 0.0f;
    float parryCooldownTimer = 0.0f;

    std::vector<Afterimage> afterimages;

    void StartAttack(int step);
    void UpdateCombatState(float dt);
};