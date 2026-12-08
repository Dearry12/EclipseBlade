#pragma once
#include "raylib.h"
#include <string>
#include <vector>

enum class TileType : char {
    Empty = '.',
    Solid = '1',
    OneWay = '2',
    Hazard = '3'
};

struct EntitySpawn {
    std::string type;
    Vector2 position;
};

struct CollisionResult {
    bool grounded = false;
    bool onWallLeft = false;
    bool onWallRight = false;
    bool hitCeiling = false;
    bool touchedHazard = false;
};

class LevelMap {
public:
    int stageId = 1;
    std::string stageName = "STAGE";
    float tileSize = 40.0f;
    int width = 0;
    int height = 0;

    Vector2 playerSpawn{120.0f, 500.0f};
    Vector2 exitPortal{1000.0f, 500.0f};
    std::vector<Vector2> anchors;
    std::vector<EntitySpawn> entitySpawns;

    bool LoadFromJSON(const std::string& filePath);
    TileType GetTile(int col, int row) const;
    CollisionResult ResolveCollisions(Rectangle& hitbox, Vector2& velocity, bool dropThroughOneWay) const;
    void Draw() const;

private:
    std::vector<std::string> grid;
};