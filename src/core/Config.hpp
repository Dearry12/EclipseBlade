#pragma once
#include "raylib.h"

namespace Config {
    constexpr int SCREEN_WIDTH = 1280;
    constexpr int SCREEN_HEIGHT = 720;
    constexpr float FIXED_DT = 1.0f / 60.0f;

    // Horizontal Movement (px/s)
    constexpr float MAX_RUN_SPEED = 360.0f;
    constexpr float GROUND_ACCEL = 2800.0f;
    constexpr float GROUND_FRICTION = 3200.0f;
    constexpr float AIR_ACCEL = 2100.0f;
    constexpr float AIR_DRAG = 900.0f;

    // Vertical Jump & Gravity
    constexpr float JUMP_VELOCITY = -640.0f;
    constexpr float DOUBLE_JUMP_VELOCITY = -560.0f;
    constexpr float GRAVITY_RISE = 1650.0f;
    constexpr float GRAVITY_FALL = 2350.0f;
    constexpr float MAX_FALL_SPEED = 920.0f;
    constexpr float JUMP_CUT_MULTIPLIER = 0.45f;

    // Responsive Input Forgiveness
    constexpr float COYOTE_TIME = 0.10f;
    constexpr float JUMP_BUFFER_TIME = 0.12f;

    // Wall Slide & Wall Jump
    constexpr float WALL_SLIDE_MAX_SPEED = 140.0f;
    constexpr float WALL_JUMP_VX = 420.0f;
    constexpr float WALL_JUMP_VY = -600.0f;
    constexpr float WALL_JUMP_LOCK_TIME = 0.14f;

    // Dash
    constexpr float DASH_SPEED = 860.0f;
    constexpr float DASH_DURATION = 0.16f;
    constexpr float DASH_COOLDOWN = 0.45f;

    // Palette ("Neon Eclipse")
    constexpr Color BG_DARK = {12, 14, 22, 255};
    constexpr Color GRID_LINE = {24, 30, 46, 255};
    constexpr Color TILE_SOLID = {28, 34, 52, 255};
    constexpr Color TILE_SOLID_BORDER = {0, 210, 255, 110};
    constexpr Color TILE_ONEWAY = {0, 210, 255, 220};
    constexpr Color TILE_HAZARD = {255, 55, 85, 255};
    constexpr Color PLAYER_CORE = {0, 220, 255, 255};
    constexpr Color PLAYER_SCARF = {255, 65, 110, 255};
    constexpr Color ANCHOR_GOLD = {255, 210, 60, 255};
}