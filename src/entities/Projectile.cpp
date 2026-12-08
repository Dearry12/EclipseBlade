#include "Projectile.hpp"
#include "../core/Config.hpp"
#include <cmath>

Projectile::Projectile(Vector2 pos, Vector2 vel, int dmg, bool playerOwned)
    : position(pos), velocity(vel), damage(dmg), fromPlayer(playerOwned), active(true) {}

void Projectile::Update(float dt, const LevelMap& map) {
    if (!active) return;
    position.x += velocity.x * dt;
    position.y += velocity.y * dt;

    int col = static_cast<int>(std::floor(position.x / map.tileSize));
    int row = static_cast<int>(std::floor(position.y / map.tileSize));
    if (map.GetTile(col, row) == TileType::Solid) {
        active = false;
    }
}

void Projectile::Deflect(Vector2 newDirection) {
    fromPlayer = true;
    damage = 55;
    float speed = std::hypot(velocity.x, velocity.y) * 1.85f;
    float len = std::hypot(newDirection.x, newDirection.y);
    if (len > 0.001f) {
        velocity = {(newDirection.x / len) * speed, (newDirection.y / len) * speed};
    } else {
        velocity.x = -velocity.x * 1.85f;
        velocity.y = -velocity.y * 1.85f;
    }
}

void Projectile::Draw() const {
    if (!active) return;
    Color core = fromPlayer ? Config::ANCHOR_GOLD : Config::TILE_HAZARD;
    DrawCircleV(position, radius + 4.0f, Fade(core, 0.35f));
    DrawCircleV(position, radius, WHITE);
    DrawCircleLinesV(position, radius + 1.0f, core);
}