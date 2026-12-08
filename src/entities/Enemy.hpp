#pragma once
#include "raylib.h"
#include "../physics/LevelMap.hpp"
#include "../physics/CombatBox.hpp"
#include "Projectile.hpp"
#include <string>
#include <vector>
#include <cstdint>

enum class EnemyKind {
    Ronin,
    Sniper
};

class Enemy {
public:
    EnemyKind kind = EnemyKind::Ronin;
    Rectangle hitbox{0.0f, 0.0f, 28.0f, 38.0f};
    Vector2 velocity{0.0f, 0.0f};
    int facing = -1;

    int maxHP = 60;
    int currentHP = 60;
    bool alive = true;

    float staggerTimer = 0.0f;
    float hitFlashTimer = 0.0f;
    uint32_t lastHitAttackId = 0;

    // Telegraph & Attack Timers
    float actionCooldown = 1.2f;
    float telegraphTimer = 0.0f;
    bool isTelegraphing = false;
    AttackHitbox meleeAttack{};

    Enemy(EnemyKind k, Vector2 spawnPos);
    void Update(float dt, Vector2 playerCenter, const LevelMap& map, std::vector<Projectile>& projectiles);
    void TakeDamage(int dmg, Vector2 kb, uint32_t attackId, float staggerDuration = 0.25f);
    void Draw() const;

    Vector2 Center() const {
        return {hitbox.x + hitbox.width * 0.5f, hitbox.y + hitbox.height * 0.5f};
    }

private:
    bool isGrounded = false;
};