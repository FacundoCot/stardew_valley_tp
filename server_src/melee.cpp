#include "melee.h"

#include <algorithm>
#include <cmath>

namespace {
const float MEMORY_SECONDS = 2.0f;
// Los enemigos frenan en el borde de la celda del jugador, que puede quedar
// apenas mas lejos que el rango.
const float RANGE_TOLERANCE = 0.05f;

// Asi el jugador siempre puede responder el golpe.
bool adjacent_cells(float x1, float y1, float x2, float y2) {
    return std::abs(std::floor(x1) - std::floor(x2)) <= 1.0f &&
           std::abs(std::floor(y1) - std::floor(y2)) <= 1.0f;
}
}  // namespace

bool chase_and_attack(EnemyWorld& world, ZoneId zone, float& x, float& y,
                      const MeleeParams& params, MeleeState& state, float dt) {
    state.cooldown_left = std::max(0.0f, state.cooldown_left - dt);

    EnemyWorld::Target target;
    if (world.visible_player(zone, x, y, params.vision_range, target)) {
        state.memory_left = MEMORY_SECONDS;
        state.last_seen_x = target.x;
        state.last_seen_y = target.y;

        if (adjacent_cells(x, y, target.x, target.y) &&
            std::hypot(target.x - x, target.y - y) <=
                params.attack_range + RANGE_TOLERANCE) {
            if (!state.in_range) {
                state.in_range = true;
                state.windup_left = params.attack_windup;
            }
            state.windup_left = std::max(0.0f, state.windup_left - dt);
            if (state.windup_left > 0.0f || state.cooldown_left > 0.0f) {
                return false;
            }
            state.cooldown_left = params.attack_cooldown;
            return world.damage_player(target.name, params.damage);
        }
    } else {
        // Lo perdio de vista: va hasta donde lo vio por ultima vez.
        state.memory_left = std::max(0.0f, state.memory_left - dt);
        if (state.memory_left <= 0.0f) {
            state.in_range = false;
            return false;
        }
    }
    state.in_range = false;

    const float dx = state.last_seen_x - x;
    const float dy = state.last_seen_y - y;
    const float step = params.move_speed * dt;
    const float sx = dx > 0 ? std::min(dx, step) : std::max(dx, -step);
    const float sy = dy > 0 ? std::min(dy, step) : std::max(dy, -step);
    bool moved = false;
    if (std::abs(dx) >= std::abs(dy)) {
        if (sx != 0 && world.can_walk(zone, x + sx, y)) {
            x += sx; moved = true;
        } else if (sy != 0 && world.can_walk(zone, x, y + sy)) {
            y += sy; moved = true;
        }
    } else {
        if (sy != 0 && world.can_walk(zone, x, y + sy)) {
            y += sy; moved = true;
        } else if (sx != 0 && world.can_walk(zone, x + sx, y)) {
            x += sx; moved = true;
        }
    }
    return moved;
}
