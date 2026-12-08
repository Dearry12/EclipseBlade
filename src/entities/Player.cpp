#include "Player.hpp"
#include "../core/Config.hpp"
#include <algorithm>
#include <cmath>

void Player::Reset(Vector2 spawnPos) {
    hitbox.x = spawnPos.x;
    hitbox.y = spawnPos.y - hitbox.height + 40.0f;
    velocity = {0.0f, 0.0f};
    facing = 1;
    currentHP = maxHP;
    chronoEnergy = 0;
    invulnTimer = 0.0f;
    isGrounded = false;
    canDoubleJump = true;
    canAirDash = true;
    isDashing = false;
    comboStep = 0;
    attackStateTimer = 0.0f;
    activeAttack.active = false;
    isParrying = false;
    isPerfectParryWindow = false;
    afterimages.clear();
}

void Player::AddChronoEnergy(int amount) {
    chronoEnergy = std::clamp(chronoEnergy + amount, 0, 100);
}

void Player::TakeDamage(int dmg, Vector2 knockback) {
    if (invulnTimer > 0.0f || isDashing) return;
    currentHP = std::max(0, currentHP - dmg);
    velocity = knockback;
    invulnTimer = 0.65f;
    comboStep = 0;
    activeAttack.active = false;
}

void Player::StartAttack(int step) {
    comboStep = step;
    activeAttack.attackInstanceId = nextAttackId++;
    activeAttack.active = false;

    if (step == 1) {
        attackStateTimer = 16.0f * Config::FIXED_DT;
        activeAttack.kind = AttackKind::Slash1;
        activeAttack.damage = 20;
        activeAttack.knockback = {facing * 140.0f, -60.0f};
        activeAttack.hitstop = 0.04f;
        velocity.x = facing * 180.0f;
    } else if (step == 2) {
        attackStateTimer = 17.0f * Config::FIXED_DT;
        activeAttack.kind = AttackKind::Slash2;
        activeAttack.damage = 25;
        activeAttack.knockback = {facing * 180.0f, -80.0f};
        activeAttack.hitstop = 0.045f;
        velocity.x = facing * 210.0f;
    } else if (step == 3) {
        attackStateTimer = 23.0f * Config::FIXED_DT;
        activeAttack.kind = AttackKind::Slash3;
        activeAttack.damage = 40;
        activeAttack.knockback = {facing * 440.0f, -210.0f};
        activeAttack.hitstop = 0.065f;
        velocity.x = facing * 300.0f;
    } else if (step == 4) {
        attackStateTimer = 20.0f * Config::FIXED_DT;
        activeAttack.kind = AttackKind::UpLauncher;
        activeAttack.damage = 22;
        activeAttack.knockback = {facing * 90.0f, -520.0f};
        activeAttack.hitstop = 0.05f;
    } else if (step == 5) {
        attackStateTimer = 0.80f;
        activeAttack.kind = AttackKind::DownPlunge;
        activeAttack.damage = 35;
        activeAttack.knockback = {facing * 240.0f, -150.0f};
        activeAttack.hitstop = 0.06f;
        velocity.x = 0.0f;
        velocity.y = 780.0f;
    } else if (step == 6) {
        // Overdrive Judgment Burst (100 Chrono Energy)
        chronoEnergy = 0;
        invulnTimer = 0.45f;
        attackStateTimer = 22.0f * Config::FIXED_DT;
        activeAttack.kind = AttackKind::OverdriveBurst;
        activeAttack.damage = 65;
        activeAttack.knockback = {facing * 360.0f, -260.0f};
        activeAttack.hitstop = 0.08f;
    }
}

void Player::UpdateCombatState(float dt) {
    if (comboResetTimer > 0.0f) {
        comboResetTimer -= dt;
        if (comboResetTimer <= 0.0f && comboStep == 0) {
            // Reset chain
        }
    }

    if (parryCooldownTimer > 0.0f) parryCooldownTimer -= dt;
    if (isParrying) {
        parryTimer -= dt;
        // First 8 frames (0.133s) = Perfect Chrono-Parry Window
        isPerfectParryWindow = (parryTimer > (22.0f - 8.0f) * Config::FIXED_DT);
        if (parryTimer <= 0.0f) {
            isParrying = false;
            isPerfectParryWindow = false;
        }
    }

    if (comboStep == 0) {
        activeAttack.active = false;
        return;
    }

    attackStateTimer -= dt;

    if (comboStep >= 1 && comboStep <= 3) {
        float total = (comboStep == 3) ? 23.0f * Config::FIXED_DT : 16.0f * Config::FIXED_DT;
        float elapsed = total - attackStateTimer;
        bool inActiveFrames = (elapsed >= 3.0f * Config::FIXED_DT && elapsed <= 9.0f * Config::FIXED_DT);
        activeAttack.active = inActiveFrames;
        float reach = (comboStep == 3) ? 62.0f : 52.0f;
        activeAttack.rect = {
            facing == 1 ? hitbox.x + hitbox.width - 4.0f : hitbox.x - reach + 4.0f,
            hitbox.y - 4.0f,
            reach,
            hitbox.height + 8.0f
        };
    } else if (comboStep == 4) {
        activeAttack.active = (attackStateTimer <= 16.0f * Config::FIXED_DT && attackStateTimer >= 10.0f * Config::FIXED_DT);
        activeAttack.rect = {hitbox.x - 14.0f, hitbox.y - 46.0f, hitbox.width + 28.0f, 50.0f};
    } else if (comboStep == 5) {
        activeAttack.active = !isGrounded;
        activeAttack.rect = {hitbox.x - 18.0f, hitbox.y + 10.0f, hitbox.width + 36.0f, hitbox.height + 16.0f};
        if (isGrounded) {
            comboStep = 0;
            activeAttack.active = false;
            return;
        }
    } else if (comboStep == 6) {
        activeAttack.active = (attackStateTimer <= 18.0f * Config::FIXED_DT && attackStateTimer >= 8.0f * Config::FIXED_DT);
        Vector2 c = Center();
        activeAttack.rect = {c.x - 220.0f, c.y - 160.0f, 440.0f, 320.0f};
    }

    if (attackStateTimer <= 0.0f) {
        if (comboStep >= 1 && comboStep <= 2) {
            comboResetTimer = 0.45f;
        }
        comboStep = 0;
        activeAttack.active = false;
    }
}

void Player::Update(float dt, const LevelMap& map) {
    invulnTimer = std::max(0.0f, invulnTimer - dt);

    for (auto& ghost : afterimages) ghost.alpha -= dt * 3.8f;
    afterimages.erase(
        std::remove_if(afterimages.begin(), afterimages.end(), [](const Afterimage& g) { return g.alpha <= 0.0f; }),
        afterimages.end()
    );

    float moveInput = 0.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  moveInput -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) moveInput += 1.0f;

    bool jumpPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
    bool jumpReleased = IsKeyReleased(KEY_SPACE) || IsKeyReleased(KEY_W) || IsKeyReleased(KEY_UP);
    bool dashPressed = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_L);
    bool attackPressed = IsKeyPressed(KEY_J) || IsKeyPressed(KEY_Z) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool parryPressed = IsKeyPressed(KEY_K) || IsKeyPressed(KEY_X) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    bool burstPressed = IsKeyPressed(KEY_Q);
    bool upHeld = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    bool downHeld = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);

    if (jumpPressed) jumpBufferTimer = Config::JUMP_BUFFER_TIME;
    else jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);

    if (isGrounded) {
        coyoteTimer = Config::COYOTE_TIME;
        canDoubleJump = true;
        canAirDash = true;
    } else {
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);
    }

    dashCooldownTimer = std::max(0.0f, dashCooldownTimer - dt);
    wallJumpLockTimer = std::max(0.0f, wallJumpLockTimer - dt);

    // Parry Input (Can cancel Slash 1 or 2)
    if (parryPressed && !isParrying && parryCooldownTimer <= 0.0f && comboStep <= 2) {
        comboStep = 0;
        activeAttack.active = false;
        isParrying = true;
        isPerfectParryWindow = true;
        parryTimer = 22.0f * Config::FIXED_DT;
        parryCooldownTimer = 0.55f;
        velocity.x *= 0.25f;
    }

    // Overdrive Burst (100 Chrono Energy)
    if (burstPressed && chronoEnergy >= 100 && comboStep == 0) {
        StartAttack(6);
    }

    // Attack Input
    if (attackPressed && !isDashing && !isParrying) {
        if (moveInput != 0.0f && comboStep == 0) facing = (moveInput > 0.0f) ? 1 : -1;

        if (!isGrounded && downHeld && comboStep == 0) {
            StartAttack(5); // Down-Plunge
        } else if (upHeld && comboStep == 0) {
            StartAttack(4); // Up-Launcher
        } else if (comboStep == 0) {
            StartAttack(1);
        } else if (comboStep == 1 && attackStateTimer < 7.0f * Config::FIXED_DT) {
            StartAttack(2);
        } else if (comboStep == 2 && attackStateTimer < 8.0f * Config::FIXED_DT) {
            StartAttack(3);
        }
    }

    // Dash Input (Can cancel attacks)
    if (dashPressed && !isDashing && dashCooldownTimer <= 0.0f && (isGrounded || canAirDash)) {
        comboStep = 0;
        activeAttack.active = false;
        isParrying = false;
        if (moveInput != 0.0f) facing = (moveInput > 0.0f) ? 1 : -1;
        isDashing = true;
        dashTimer = Config::DASH_DURATION;
        dashCooldownTimer = Config::DASH_COOLDOWN;
        if (!isGrounded) canAirDash = false;
        velocity.x = facing * Config::DASH_SPEED;
        velocity.y = 0.0f;
    }

    UpdateCombatState(dt);

    if (isDashing) {
        dashTimer -= dt;
        afterimageSpawnTimer -= dt;
        if (afterimageSpawnTimer <= 0.0f) {
            afterimages.push_back({hitbox, 0.75f});
            afterimageSpawnTimer = 0.025f;
        }
        if (dashTimer <= 0.0f) {
            isDashing = false;
            velocity.x *= 0.55f;
        }
    } else {
        if (wallJumpLockTimer <= 0.0f && comboStep == 0 && !isParrying) {
            if (moveInput != 0.0f) {
                facing = (moveInput > 0.0f) ? 1 : -1;
                float accel = isGrounded ? Config::GROUND_ACCEL : Config::AIR_ACCEL;
                velocity.x += moveInput * accel * dt;
                velocity.x = std::clamp(velocity.x, -Config::MAX_RUN_SPEED, Config::MAX_RUN_SPEED);
            } else {
                float decel = isGrounded ? Config::GROUND_FRICTION : Config::AIR_DRAG;
                if (std::abs(velocity.x) <= decel * dt) velocity.x = 0.0f;
                else velocity.x -= (velocity.x > 0.0f ? 1.0f : -1.0f) * decel * dt;
            }
        } else if (comboStep >= 1 && comboStep <= 3) {
            velocity.x *= std::pow(0.01f, dt);
        }

        if (jumpBufferTimer > 0.0f && comboStep == 0 && !isParrying) {
            if (coyoteTimer > 0.0f) {
                velocity.y = Config::JUMP_VELOCITY;
                isGrounded = false;
                coyoteTimer = 0.0f;
                jumpBufferTimer = 0.0f;
            } else if (onWallLeft || onWallRight) {
                int wallDir = onWallLeft ? 1 : -1;
                facing = wallDir;
                velocity.x = wallDir * Config::WALL_JUMP_VX;
                velocity.y = Config::WALL_JUMP_VY;
                wallJumpLockTimer = Config::WALL_JUMP_LOCK_TIME;
                jumpBufferTimer = 0.0f;
                canAirDash = true;
            } else if (canDoubleJump) {
                velocity.y = Config::DOUBLE_JUMP_VELOCITY;
                canDoubleJump = false;
                jumpBufferTimer = 0.0f;
                afterimages.push_back({hitbox, 0.5f});
            }
        }

        if (jumpReleased && velocity.y < 0.0f) {
            velocity.y *= Config::JUMP_CUT_MULTIPLIER;
        }

        if (comboStep != 5) {
            float grav = (velocity.y < 0.0f) ? Config::GRAVITY_RISE : Config::GRAVITY_FALL;
            velocity.y = std::min(Config::MAX_FALL_SPEED, velocity.y + grav * dt);
        }

        bool slidingWall = !isGrounded && velocity.y > 0.0f &&
                           ((onWallLeft && moveInput < 0.0f) || (onWallRight && moveInput > 0.0f));
        if (slidingWall) {
            velocity.y = std::min(velocity.y, Config::WALL_SLIDE_MAX_SPEED);
        }
    }

    hitbox.x += velocity.x * dt;
    hitbox.y += velocity.y * dt;

    CollisionResult col = map.ResolveCollisions(hitbox, velocity, downHeld && isGrounded && !attackPressed);
    isGrounded = col.grounded;
    onWallLeft = col.onWallLeft;
    onWallRight = col.onWallRight;

    if (col.touchedHazard || hitbox.y > map.height * map.tileSize + 120.0f || currentHP <= 0) {
        Reset(map.playerSpawn);
    }
}

void Player::Draw() const {
    for (const auto& ghost : afterimages) {
        DrawRectangleRec(ghost.rect, Fade(Config::PLAYER_CORE, ghost.alpha * 0.5f));
    }

    Color bodyCol = Config::PLAYER_CORE;
    if (invulnTimer > 0.0f && static_cast<int>(invulnTimer * 25.0f) % 2 == 0) {
        bodyCol = Fade(WHITE, 0.45f);
    }

    DrawRectangleRec(hitbox, bodyCol);
    DrawRectangleLinesEx(hitbox, 1.5f, WHITE);

    float eyeX = (facing == 1) ? (hitbox.x + hitbox.width - 9.0f) : (hitbox.x + 3.0f);
    DrawRectangleRec({eyeX, hitbox.y + 8.0f, 6.0f, 4.0f}, WHITE);

    float scarfX = (facing == 1) ? (hitbox.x - 8.0f) : (hitbox.x + hitbox.width);
    DrawRectangleRec({scarfX, hitbox.y + 12.0f, 8.0f, 5.0f}, Config::PLAYER_SCARF);

    // Parry Shield Visual
    if (isParrying) {
        Color shieldCol = isPerfectParryWindow ? Config::ANCHOR_GOLD : Fade(Config::PLAYER_CORE, 0.65f);
        DrawCircleLinesV(Center(), isPerfectParryWindow ? 28.0f : 22.0f, shieldCol);
    }

    // Active Slash Arc Visual
    if (activeAttack.active) {
        Color slashCol = (comboStep == 3 || comboStep == 6) ? Config::ANCHOR_GOLD : Config::PLAYER_CORE;
        DrawRectangleRec(activeAttack.rect, Fade(slashCol, 0.35f));
        DrawRectangleLinesEx(activeAttack.rect, 2.0f, WHITE);
    }
}