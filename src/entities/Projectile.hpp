#pragma once
#include "raylib.h"
#include "../physics/LevelMap.hpp"

class Projectile {
public:
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float radius = 7.0f;
    int damage = 20;
    bool fromPlayer = false;
    bool active = true;

    Projectile(Vector2 pos, Vector2 vel, int dmg, bool playerOwned);
    void Update(float dt, const LevelMap& map);
    void Deflect(Vector2 newDirection);
    void Draw() const;
    Rectangle Bounds() const {
        return {position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f};
    }
};