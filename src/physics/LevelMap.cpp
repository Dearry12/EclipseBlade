#include "LevelMap.hpp"
#include "../core/Config.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <cmath>
#include <algorithm>

using json = nlohmann::json;

bool LevelMap::LoadFromJSON(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) return false;

    json data;
    file >> data;

    stageId = data.value("stage_id", 1);
    stageName = data.value("name", "UNKNOWN SECTOR");
    tileSize = data.value("tile_size", 40.0f);
    width = data.value("width", 0);
    height = data.value("height", 0);

    grid.clear();
    if (data.contains("tiles") && data["tiles"].is_array()) {
        for (const auto& rowStr : data["tiles"]) {
            grid.push_back(rowStr.get<std::string>());
        }
    }

    if (data.contains("player_spawn") && data["player_spawn"].size() == 2) {
        playerSpawn = {
            data["player_spawn"][0].get<float>() * tileSize,
            data["player_spawn"][1].get<float>() * tileSize
        };
    }

    if (data.contains("exit_portal") && data["exit_portal"].size() == 2) {
        exitPortal = {
            data["exit_portal"][0].get<float>() * tileSize,
            data["exit_portal"][1].get<float>() * tileSize
        };
    }

    anchors.clear();
    if (data.contains("anchors")) {
        for (const auto& a : data["anchors"]) {
            anchors.push_back({
                (a.value("x", 0.0f) + 0.5f) * tileSize,
                (a.value("y", 0.0f) + 0.5f) * tileSize
            });
        }
    }

    entitySpawns.clear();
    if (data.contains("entities")) {
        for (const auto& e : data["entities"]) {
            entitySpawns.push_back({
                e.value("type", ""),
                { e.value("x", 0.0f) * tileSize, e.value("y", 0.0f) * tileSize }
            });
        }
    }

    return true;
}

TileType LevelMap::GetTile(int col, int row) const {
    if (row < 0 || row >= static_cast<int>(grid.size())) return TileType::Solid;
    if (col < 0 || col >= static_cast<int>(grid[row].size())) return TileType::Solid;
    char c = grid[row][col];
    switch (c) {
        case '1': return TileType::Solid;
        case '2': return TileType::OneWay;
        case '3': return TileType::Hazard;
        default:  return TileType::Empty;
    }
}

CollisionResult LevelMap::ResolveCollisions(Rectangle& hitbox, Vector2& velocity, bool dropThroughOneWay) const {
    CollisionResult result;
    const float eps = 0.05f;

    // 1. Horizontal Axis Resolution
    int minCol = static_cast<int>(std::floor(hitbox.x / tileSize));
    int maxCol = static_cast<int>(std::floor((hitbox.x + hitbox.width - eps) / tileSize));
    int minRow = static_cast<int>(std::floor((hitbox.y + 2.0f) / tileSize));
    int maxRow = static_cast<int>(std::floor((hitbox.y + hitbox.height - 2.0f) / tileSize));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            TileType t = GetTile(c, r);
            if (t == TileType::Hazard) {
                result.touchedHazard = true;
            } else if (t == TileType::Solid) {
                Rectangle tileRect{c * tileSize, r * tileSize, tileSize, tileSize};
                if (CheckCollisionRecs(hitbox, tileRect)) {
                    if (velocity.x > 0.0f) {
                        hitbox.x = tileRect.x - hitbox.width;
                        velocity.x = 0.0f;
                        result.onWallRight = true;
                    } else if (velocity.x < 0.0f) {
                        hitbox.x = tileRect.x + tileRect.width;
                        velocity.x = 0.0f;
                        result.onWallLeft = true;
                    }
                }
            }
        }
    }

    // Check slight wall adjacency even when vx == 0 (for wall-slide grip)
    int leftCheckCol = static_cast<int>(std::floor((hitbox.x - 1.5f) / tileSize));
    int rightCheckCol = static_cast<int>(std::floor((hitbox.x + hitbox.width + 1.5f) / tileSize));
    for (int r = minRow; r <= maxRow; ++r) {
        if (GetTile(leftCheckCol, r) == TileType::Solid) result.onWallLeft = true;
        if (GetTile(rightCheckCol, r) == TileType::Solid) result.onWallRight = true;
    }

    // 2. Vertical Axis Resolution
    float prevBottom = (hitbox.y + hitbox.height) - (velocity.y * Config::FIXED_DT);
    minCol = static_cast<int>(std::floor((hitbox.x + 2.0f) / tileSize));
    maxCol = static_cast<int>(std::floor((hitbox.x + hitbox.width - 2.0f) / tileSize));
    minRow = static_cast<int>(std::floor(hitbox.y / tileSize));
    maxRow = static_cast<int>(std::floor((hitbox.y + hitbox.height - eps) / tileSize));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            TileType t = GetTile(c, r);
            if (t == TileType::Hazard) {
                result.touchedHazard = true;
            } else if (t == TileType::Solid) {
                Rectangle tileRect{c * tileSize, r * tileSize, tileSize, tileSize};
                if (CheckCollisionRecs(hitbox, tileRect)) {
                    if (velocity.y > 0.0f) {
                        hitbox.y = tileRect.y - hitbox.height;
                        velocity.y = 0.0f;
                        result.grounded = true;
                    } else if (velocity.y < 0.0f) {
                        hitbox.y = tileRect.y + tileRect.height;
                        velocity.y = 0.0f;
                        result.hitCeiling = true;
                    }
                }
            } else if (t == TileType::OneWay && !dropThroughOneWay && velocity.y >= 0.0f) {
                float platformTop = r * tileSize;
                if (prevBottom <= platformTop + 6.0f && (hitbox.y + hitbox.height) >= platformTop) {
                    hitbox.y = platformTop - hitbox.height;
                    velocity.y = 0.0f;
                    result.grounded = true;
                }
            }
        }
    }

    return result;
}

void LevelMap::Draw() const {
    for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
        for (int c = 0; c < static_cast<int>(grid[r].size()); ++c) {
            TileType t = GetTile(c, r);
            if (t == TileType::Empty) continue;

            float x = c * tileSize;
            float y = r * tileSize;

            if (t == TileType::Solid) {
                DrawRectangleRec({x, y, tileSize, tileSize}, Config::TILE_SOLID);
                DrawRectangleLinesEx({x, y, tileSize, tileSize}, 1.0f, Config::TILE_SOLID_BORDER);
            } else if (t == TileType::OneWay) {
                DrawRectangleRec({x, y, tileSize, 6.0f}, Config::TILE_ONEWAY);
            } else if (t == TileType::Hazard) {
                Vector2 p1{x + tileSize * 0.5f, y + 6.0f};
                Vector2 p2{x + 4.0f, y + tileSize};
                Vector2 p3{x + tileSize - 4.0f, y + tileSize};
                DrawTriangle(p1, p2, p3, Config::TILE_HAZARD);
            }
        }
    }

    // Draw Grapple Anchor Nodes
    for (const auto& anchor : anchors) {
        DrawCircleLinesV(anchor, 14.0f, Fade(Config::ANCHOR_GOLD, 0.45f));
        DrawCircleV(anchor, 5.0f, Config::ANCHOR_GOLD);
    }

    // Draw Exit Portal
    DrawRectangleLinesEx({exitPortal.x, exitPortal.y - 20.0f, tileSize, tileSize + 20.0f}, 2.5f, Color{40, 240, 140, 255});
    DrawRectangleRec({exitPortal.x + 6.0f, exitPortal.y - 14.0f, tileSize - 12.0f, tileSize + 14.0f}, Color{40, 240, 140, 50});
}