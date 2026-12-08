#include "raylib.h"
#include "core/Config.hpp"
#include "core/CameraRig.hpp"
#include "physics/LevelMap.hpp"
#include "entities/Player.hpp"
#include "entities/Enemy.hpp"
#include "entities/Projectile.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

static void SpawnEnemiesFromMap(const LevelMap& level, std::vector<Enemy>& enemies) {
    enemies.clear();
    for (const auto& sp : level.entitySpawns) {
        if (sp.type == "ronin") {
            enemies.emplace_back(EnemyKind::Ronin, sp.position);
        } else if (sp.type == "sniper") {
            enemies.emplace_back(EnemyKind::Sniper, sp.position);
        }
    }
}

int main() {
    InitWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, "ECLIPSE BLADE // Combat & Chrono-Parry");
    SetTargetFPS(60);

    LevelMap level;
    level.LoadFromJSON("assets/levels/stage1.json");

    Player player;
    player.Reset(level.playerSpawn);

    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    SpawnEnemiesFromMap(level, enemies);

    CameraRig camRig;
    camRig.Init(player.Center());

    float accumulator = 0.0f;
    float hitstopTimer = 0.0f;
    float chronoSlowMoTimer = 0.0f;

    while (!WindowShouldClose()) {
        float frameTime = GetFrameTime();
        if (frameTime > 0.05f) frameTime = 0.05f;
        accumulator += frameTime;

        while (accumulator >= Config::FIXED_DT) {
            if (IsKeyPressed(KEY_R)) {
                player.Reset(level.playerSpawn);
                projectiles.clear();
                SpawnEnemiesFromMap(level, enemies);
                chronoSlowMoTimer = 0.0f;
                camRig.AddTrauma(0.35f);
            }

            if (hitstopTimer > 0.0f) {
                hitstopTimer -= Config::FIXED_DT;
            } else {
                chronoSlowMoTimer = std::max(0.0f, chronoSlowMoTimer - Config::FIXED_DT);
                float enemyTimeScale = (chronoSlowMoTimer > 0.0f) ? 0.25f : 1.0f;
                float enemyDt = Config::FIXED_DT * enemyTimeScale;

                player.Update(Config::FIXED_DT, level);

                // Player Attack Hitbox vs Enemies
                if (player.activeAttack.active) {
                    for (auto& enemy : enemies) {
                        if (enemy.alive && CheckCollisionRecs(player.activeAttack.rect, enemy.hitbox)) {
                            uint32_t atkId = player.activeAttack.attackInstanceId;
                            if (enemy.lastHitAttackId != atkId) {
                                enemy.TakeDamage(player.activeAttack.damage, player.activeAttack.knockback, atkId);
                                player.AddChronoEnergy(15);
                                hitstopTimer = player.activeAttack.hitstop;
                                camRig.AddTrauma(0.32f);
                            }
                        }
                    }
                }

                // Update Enemies & Enemy Melee vs Player / Parry
                for (auto& enemy : enemies) {
                    if (!enemy.alive) continue;
                    enemy.Update(enemyDt, player.Center(), level, projectiles);

                    if (enemy.meleeAttack.active && CheckCollisionRecs(enemy.meleeAttack.rect, player.hitbox)) {
                        if (player.isPerfectParryWindow) {
                            enemy.TakeDamage(15, {-enemy.facing * 260.0f, -150.0f}, 0, 1.3f);
                            player.AddChronoEnergy(35);
                            chronoSlowMoTimer = 1.5f;
                            hitstopTimer = 0.075f;
                            camRig.AddTrauma(0.55f);
                        } else {
                            player.TakeDamage(enemy.meleeAttack.damage, enemy.meleeAttack.knockback);
                            camRig.AddTrauma(0.45f);
                        }
                    }
                }

                // Update Projectiles & Deflection Parry
                for (auto& proj : projectiles) {
                    if (!proj.active) continue;
                    proj.Update(proj.fromPlayer ? Config::FIXED_DT : enemyDt, level);

                    if (!proj.fromPlayer && CheckCollisionRecs(proj.Bounds(), player.hitbox)) {
                        if (player.isParrying) {
                            // Aim deflected bolt toward nearest enemy or reverse direction
                            Vector2 deflectDir{-proj.velocity.x, -proj.velocity.y};
                            for (const auto& enemy : enemies) {
                                if (enemy.alive) {
                                    deflectDir = {enemy.Center().x - proj.position.x, enemy.Center().y - proj.position.y};
                                    break;
                                }
                            }
                            proj.Deflect(deflectDir);
                            player.AddChronoEnergy(35);
                            if (player.isPerfectParryWindow) {
                                chronoSlowMoTimer = 1.5f;
                                hitstopTimer = 0.07f;
                            }
                            camRig.AddTrauma(0.45f);
                        } else {
                            player.TakeDamage(proj.damage, {(proj.velocity.x > 0 ? 1.0f : -1.0f) * 240.0f, -140.0f});
                            proj.active = false;
                            camRig.AddTrauma(0.40f);
                        }
                    } else if (proj.fromPlayer) {
                        for (auto& enemy : enemies) {
                            if (enemy.alive && CheckCollisionRecs(proj.Bounds(), enemy.hitbox)) {
                                enemy.TakeDamage(proj.damage, {(proj.velocity.x > 0 ? 1.0f : -1.0f) * 320.0f, -180.0f}, 0, 0.5f);
                                proj.active = false;
                                hitstopTimer = 0.055f;
                                camRig.AddTrauma(0.45f);
                                break;
                            }
                        }
                    }
                }

                projectiles.erase(
                    std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.active; }),
                    projectiles.end()
                );
            }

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
            for (int x = 0; x < level.width * 40; x += 80) {
                DrawLine(x, 0, x, level.height * 40, Config::GRID_LINE);
            }
            for (int y = 0; y < level.height * 40; y += 80) {
                DrawLine(0, y, level.width * 40, y, Config::GRID_LINE);
            }

            level.Draw();
            for (const auto& enemy : enemies) enemy.Draw();
            for (const auto& proj : projectiles) proj.Draw();
            player.Draw();
        EndMode2D();

        // Chrono-Fracture Slow-Mo Vignette Border
        if (chronoSlowMoTimer > 0.0f) {
            DrawRectangleLinesEx({0, 0, static_cast<float>(Config::SCREEN_WIDTH), static_cast<float>(Config::SCREEN_HEIGHT)}, 6.0f, Config::ANCHOR_GOLD);
            DrawText("CHRONO-FRACTURE ACTIVE (0.25x)", Config::SCREEN_WIDTH / 2 - 140, 24, 16, Config::ANCHOR_GOLD);
        }

        // Tactical HUD (HP + Chrono Energy)
        DrawRectangle(16, 16, 430, 82, Fade(BLACK, 0.72f));
        DrawRectangleLines(16, 16, 430, 82, Config::TILE_SOLID_BORDER);
        DrawText(level.stageName.c_str(), 28, 22, 14, Config::PLAYER_CORE);

        // HP Bar
        DrawText("HP", 28, 44, 12, WHITE);
        DrawRectangle(62, 44, 150, 12, Fade(RED, 0.25f));
        DrawRectangle(62, 44, static_cast<int>(150.0f * (static_cast<float>(player.currentHP) / player.maxHP)), 12, Config::TILE_HAZARD);

        // Chrono Gauge
        DrawText("CHRONO", 225, 44, 12, Config::ANCHOR_GOLD);
        DrawRectangle(285, 44, 145, 12, Fade(Config::ANCHOR_GOLD, 0.22f));
        DrawRectangle(285, 44, static_cast<int>(145.0f * (player.chronoEnergy / 100.0f)), 12, Config::ANCHOR_GOLD);

        DrawText("J/Click: 3-Hit Slash | K/RClick: Parry | Q: Burst | SHIFT: Dash", 28, 68, 11, LIGHTGRAY);
        DrawFPS(Config::SCREEN_WIDTH - 90, 20);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}