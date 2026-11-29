#include "trap.h"

#include <cmath>

namespace {
void direction_step(FlameDirection direction, int& dx, int& dy) {
    dx = 0;
    dy = 0;
    switch (direction) {
        case FlameDirection::UP:    dy = -1; break;
        case FlameDirection::DOWN:  dy = 1;  break;
        case FlameDirection::LEFT:  dx = -1; break;
        case FlameDirection::RIGHT: dx = 1;  break;
    }
}
}  // namespace

Trap::Trap(ZoneId zone_param, TrapKind kind_param, int x_param, int y_param,
           FlameDirection direction, const TrapTimings& timings_param,
           float phase, const World& world)
    : zone(zone_param), kind(kind_param), x(x_param), y(y_param),
      timings(timings_param),
      timer(std::fmod(phase, timings_param.period)) {
    if (kind == TrapKind::SPIKES) {
        hazard.push_back({x, y});
        return;
    }

    int dx = 0;
    int dy = 0;
    direction_step(direction, dx, dy);
    for (int i = 1; i <= timings.max_flame_length; ++i) {
        const int cell_x = x + dx * i;
        const int cell_y = y + dy * i;
        // is_walkable takes continuous coordinates, so we use the cell center
        if (!world.is_walkable(zone, cell_x + 0.5f, cell_y + 0.5f)) {
            break;
        }
        hazard.push_back({cell_x, cell_y});
    }
}

void Trap::update(float dt) {
    timer = std::fmod(timer + dt, timings.period);
    const bool now_active = timer < timings.active_time;
    if (active && !now_active) {
        // when an activation ends, forget the hits so the next cycle can hurt again
        hit_this_activation.clear();
    }
    active = now_active;
}

bool Trap::covers(int cell_x, int cell_y) const {
    if (!active) {
        return false;
    }
    for (const TrapCell& cell : hazard) {
        if (cell.x == cell_x && cell.y == cell_y) {
            return true;
        }
    }
    return false;
}

bool Trap::register_hit(const std::string& player_name) {
    return hit_this_activation.insert(player_name).second;
}