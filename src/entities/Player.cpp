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
    isGrounded = false;
    canDoubleJump = true;
    canAirDash = true;
    isDashing = false;
    coyoteTimer = 0.0f;
    jumpBufferTimer = 0.0f;
    afterimages.clear();
}

void Player::Update(float dt, const LevelMap& map) {
    // Update Afterimages
    for (auto& ghost : afterimages) {
        ghost.alpha -= dt * 3.8f;
    }
    afterimages.erase(
        std::remove_if(afterimages.begin(), afterimages.end(), [](const Afterimage& g) { return g.alpha <= 0.0f; }),
        afterimages.end()
    );

    // Input Reading (Keyboard WASD / Arrows + Space/Z/K Jump + Shift/L Dash)
    float moveInput = 0.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  moveInput -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) moveInput += 1.0f;

    bool jumpPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_Z);
    bool jumpReleased = IsKeyReleased(KEY_SPACE) || IsKeyReleased(KEY_W) || IsKeyReleased(KEY_UP) || IsKeyReleased(KEY_Z);
    bool dashPressed = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT) || IsKeyPressed(KEY_X) || IsKeyPressed(KEY_L);
    bool dropDown = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);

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

    // Trigger Dash
    if (dashPressed && !isDashing && dashCooldownTimer <= 0.0f && (isGrounded || canAirDash)) {
        if (moveInput != 0.0f) facing = (moveInput > 0.0f) ? 1 : -1;
        isDashing = true;
        dashTimer = Config::DASH_DURATION;
        dashCooldownTimer = Config::DASH_COOLDOWN;
        if (!isGrounded) canAirDash = false;
        velocity.x = facing * Config::DASH_SPEED;
        velocity.y = 0.0f;
    }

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
        // Horizontal Acceleration / Friction
        if (wallJumpLockTimer <= 0.0f) {
            if (moveInput != 0.0f) {
                facing = (moveInput > 0.0f) ? 1 : -1;
                float accel = isGrounded ? Config::GROUND_ACCEL : Config::AIR_ACCEL;
                velocity.x += moveInput * accel * dt;
                velocity.x = std::clamp(velocity.x, -Config::MAX_RUN_SPEED, Config::MAX_RUN_SPEED);
            } else {
                float decel = isGrounded ? Config::GROUND_FRICTION : Config::AIR_DRAG;
                if (std::abs(velocity.x) <= decel * dt) {
                    velocity.x = 0.0f;
                } else {
                    velocity.x -= (velocity.x > 0.0f ? 1.0f : -1.0f) * decel * dt;
                }
            }
        }

        // Jump Execution (Ground/Coyote -> Wall Jump -> Double Jump)
        if (jumpBufferTimer > 0.0f) {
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

        // Variable Jump Height (Jump Cut)
        if (jumpReleased && velocity.y < 0.0f) {
            velocity.y *= Config::JUMP_CUT_MULTIPLIER;
        }

        // Gravity & Wall Slide
        float grav = (velocity.y < 0.0f) ? Config::GRAVITY_RISE : Config::GRAVITY_FALL;
        velocity.y = std::min(Config::MAX_FALL_SPEED, velocity.y + grav * dt);

        bool slidingWall = !isGrounded && velocity.y > 0.0f &&
                           ((onWallLeft && moveInput < 0.0f) || (onWallRight && moveInput > 0.0f));
        if (slidingWall) {
            velocity.y = std::min(velocity.y, Config::WALL_SLIDE_MAX_SPEED);
        }
    }

    // Apply Velocity & Resolve Tilemap Collisions
    hitbox.x += velocity.x * dt;
    hitbox.y += velocity.y * dt;

    CollisionResult col = map.ResolveCollisions(hitbox, velocity, dropDown && isGrounded);
    isGrounded = col.grounded;
    onWallLeft = col.onWallLeft;
    onWallRight = col.onWallRight;

    if (col.touchedHazard || hitbox.y > map.height * map.tileSize + 120.0f) {
        Reset(map.playerSpawn);
    }
}

void Player::Draw() const {
    for (const auto& ghost : afterimages) {
        DrawRectangleRec(ghost.rect, Fade(Config::PLAYER_CORE, ghost.alpha * 0.5f));
    }

    // Character Silhouette
    DrawRectangleRec(hitbox, Config::PLAYER_CORE);
    DrawRectangleLinesEx(hitbox, 1.5f, WHITE);

    // Visor & Flowing Scarf Indicator
    float eyeX = (facing == 1) ? (hitbox.x + hitbox.width - 9.0f) : (hitbox.x + 3.0f);
    DrawRectangleRec({eyeX, hitbox.y + 8.0f, 6.0f, 4.0f}, WHITE);

    float scarfX = (facing == 1) ? (hitbox.x - 8.0f) : (hitbox.x + hitbox.width);
    DrawRectangleRec({scarfX, hitbox.y + 12.0f, 8.0f, 5.0f}, Config::PLAYER_SCARF);
}