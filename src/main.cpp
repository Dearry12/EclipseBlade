#include "raylib.h"
#include "core/Config.hpp"
#include "core/CameraRig.hpp"
#include "physics/LevelMap.hpp"
#include "entities/Player.hpp"

int main() {
    InitWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, "ECLIPSE BLADE // Stage 01");
    SetTargetFPS(60);

    LevelMap level;
    level.LoadFromJSON("assets/levels/stage1.json");

    Player player;
    player.Reset(level.playerSpawn);

    CameraRig camRig;
    camRig.Init(player.Center());

    float accumulator = 0.0f;

    while (!WindowShouldClose()) {
        float frameTime = GetFrameTime();
        if (frameTime > 0.05f) frameTime = 0.05f;
        accumulator += frameTime;

        while (accumulator >= Config::FIXED_DT) {
            if (IsKeyPressed(KEY_R)) {
                player.Reset(level.playerSpawn);
                camRig.AddTrauma(0.35f);
            }
            player.Update(Config::FIXED_DT, level);
            camRig.Update(
                Config::FIXED_DT,
                player.Center(),
                player.facing,
                level.width * level.tileSize,
                level.height * level.tileSize
            );
            accumulator -= Config::FIXED_DT;
        }

        BeginDrawing();
        ClearBackground(Config::BG_DARK);

        BeginMode2D(camRig.camera);
            // Subtle Parallax Background Grid
            for (int x = 0; x < level.width * 40; x += 80) {
                DrawLine(x, 0, x, level.height * 40, Config::GRID_LINE);
            }
            for (int y = 0; y < level.height * 40; y += 80) {
                DrawLine(0, y, level.width * 40, y, Config::GRID_LINE);
            }

            level.Draw();
            player.Draw();
        EndMode2D();

        // Minimal Tactical HUD
        DrawRectangle(16, 16, 360, 56, Fade(BLACK, 0.65f));
        DrawRectangleLines(16, 16, 360, 56, Config::TILE_SOLID_BORDER);
        DrawText(level.stageName.c_str(), 28, 24, 16, Config::PLAYER_CORE);
        DrawText("A/D: Move | SPACE: Jump/WallJump | SHIFT: Dash | R: Reset", 28, 46, 11, LIGHTGRAY);
        DrawFPS(Config::SCREEN_WIDTH - 90, 20);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}