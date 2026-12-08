#include "Enemy.hpp"
#include "../core/Config.hpp"
#include <cmath>
#include <algorithm>

Enemy::Enemy(EnemyKind k, Vector2 spawnPos) : kind(k) {
    hitbox.x = spawnPos.x;
    hitbox.y = spawnPos.y - hitbox.height + 40.0f;
    if (kind == EnemyKind::Ronin) {
        maxHP = currentHP = 60;
    } else {
        maxHP = currentHP = 45;
    }
}

void Enemy::TakeDamage(int dmg, Vector2 kb, uint32_t attackId, float staggerDuration) {
    if (!alive) return;
    if (attackId != 0 && attackId == lastHitAttackId) return;
    if (attackId != 0) lastHitAttackId = attackId;

    currentHP = std::max(0, currentHP - dmg);
    velocity = kb;
    isGrounded = false;
    isTelegraphing = false;
    meleeAttack.active = false;
    staggerTimer = std::max(staggerTimer, staggerDuration);
    hitFlashTimer = 0.12f;

    if (currentHP <= 0) {
        alive = false;
    }
}

void Enemy::Update(float dt, Vector2 playerCenter, const LevelMap& map, std::vector<Projectile>& projectiles) {
    if (!alive) return;

    hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
    staggerTimer = std::max(0.0f, staggerTimer - dt);
    meleeAttack.active = false;

    Vector2 c = Center();
    float dx = playerCenter.x - c.x;
    float dy = playerCenter.y - c.y;
    float dist = std::hypot(dx, dy);

    if (staggerTimer > 0.0f) {
        velocity.x *= std::pow(0.05f, dt);
    } else {
        if (dx != 0.0f) facing = (dx > 0.0f) ? 1 : -1;
        actionCooldown = std::max(0.0f, actionCooldown - dt);

        if (kind == EnemyKind::Ronin) {
            if (isTelegraphing) {
                telegraphTimer -= dt;
                velocity.x = 0.0f;
                if (telegraphTimer <= 0.0f) {
                    isTelegraphing = false;
                    velocity.x = facing * 560.0f;
                    actionCooldown = 1.4f;
                    meleeAttack.active = true;
                    meleeAttack.damage = 20;
                    meleeAttack.knockback = {facing * 320.0f, -180.0f};
                }
            } else if (std::abs(velocity.x) > 220.0f) {
                // Active Lunge Hitbox
                meleeAttack.active = true;
                meleeAttack.rect = {
                    facing == 1 ? hitbox.x + hitbox.width : hitbox.x - 24.0f,
                    hitbox.y + 4.0f,
                    24.0f,
                    hitbox.height - 8.0f
                };
                velocity.x *= std::pow(0.02f, dt);
            } else if (dist < 320.0f && std::abs(dy) < 90.0f) {
                if (dist > 85.0f) {
                    velocity.x = facing * 150.0f;
                } else if (actionCooldown <= 0.0f) {
                    isTelegraphing = true;
                    telegraphTimer = 0.42f;
                }
            } else {
                velocity.x = 0.0f;
            }
        } else if (kind == EnemyKind::Sniper) {
            velocity.x = 0.0f;
            if (isTelegraphing) {
                telegraphTimer -= dt;
                if (telegraphTimer <= 0.0f) {
                    isTelegraphing = false;
                    actionCooldown = 2.0f;
                    float len = std::max(1.0f, dist);
                    Vector2 dir{dx / len, dy / len};
                    projectiles.emplace_back(c, Vector2{dir.x * 640.0f, dir.y * 640.0f}, 20, false);
                }
            } else if (dist < 560.0f && actionCooldown <= 0.0f) {
                isTelegraphing = true;
                telegraphTimer = 0.85f;
            }
        }
    }

    velocity.y = std::min(Config::MAX_FALL_SPEED, velocity.y + Config::GRAVITY_FALL * dt);
    hitbox.x += velocity.x * dt;
    hitbox.y += velocity.y * dt;

    CollisionResult col = map.ResolveCollisions(hitbox, velocity, false);
    isGrounded = col.grounded;
}

void Enemy::Draw() const {
    if (!alive) return;

    Color bodyColor = (kind == EnemyKind::Ronin) ? Color{220, 45, 75, 255} : Color{175, 70, 245, 255};
    if (hitFlashTimer > 0.0f) bodyColor = WHITE;
    else if (staggerTimer > 0.0f) bodyColor = Color{120, 130, 150, 255};

    DrawRectangleRec(hitbox, bodyColor);
    DrawRectangleLinesEx(hitbox, 1.5f, staggerTimer > 0.0f ? YELLOW : WHITE);

    // HP Bar
    float barW = 34.0f;
    float hpRatio = static_cast<float>(currentHP) / static_cast<float>(maxHP);
    DrawRectangle(static_cast<int>(hitbox.x - 3), static_cast<int>(hitbox.y - 10), static_cast<int>(barW), 4, Fade(BLACK, 0.7f));
    DrawRectangle(static_cast<int>(hitbox.x - 3), static_cast<int>(hitbox.y - 10), static_cast<int>(barW * hpRatio), 4, Color{255, 70, 95, 255});

    // Telegraph Indicator
    if (isTelegraphing) {
        Vector2 c = Center();
        if (kind == EnemyKind::Ronin) {
            DrawCircleV({c.x + facing * 10.0f, hitbox.y - 18.0f}, 6.0f, YELLOW);
        } else if (kind == EnemyKind::Sniper) {
            Color laserCol = (telegraphTimer < 0.25f) ? RED : Fade(YELLOW, 0.65f);
            DrawLineEx(c, {c.x + facing * 480.0f, c.y}, 2.0f, laserCol);
        }
    }
}