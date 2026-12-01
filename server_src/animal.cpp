#include "animal.h"

#include <cstdlib>

static const int MOVEMENT_RADIUS = 2;

Animal::Animal(CellPos position):
        position(position),
        spawn_position(position) {}

bool Animal::has_product() const {
    return pending_products > 0;
}

bool Animal::collect() {
    if (!has_product()) {
        return false;
    }

    --pending_products;
    return true;
}

CellPos Animal::get_position() const {
    return position;
}

void Animal::move_to(CellPos new_position) {
    position = new_position;
}

std::optional<CellPos> Animal::next_position(float dt, Random& rng) {

    movement_cooldown -= dt;

    if (movement_cooldown > 0.0f) {
        return std::nullopt;
    }

    movement_cooldown =
        static_cast<float>(rng.range(2, 5));

    const CellPos directions[] = {
        {0, -1},
        {0, 1},
        {-1, 0},
        {1, 0}
    };

    const CellPos direction = directions[rng.range(0, 3)];

    const CellPos next{
        position.x + direction.x,
        position.y + direction.y
    };

    if (std::abs(next.x - spawn_position.x) > MOVEMENT_RADIUS ||
        std::abs(next.y - spawn_position.y) > MOVEMENT_RADIUS) {
        return std::nullopt;
    }

    return next;
}

CellPos Animal::get_spawn_position() const {
    return spawn_position;
}

int Animal::get_pending_products() const {
    return pending_products;
}

int Animal::get_days_without_production() const {
    return days_without_production;
}

void Animal::prepare_product() {
    if (!has_product()) {
        pending_products = 1;
        days_without_production = 0;
    }
}

void Animal::restore_state(CellPos pos, int days, int products) {
    position = pos;
    days_without_production = days;
    pending_products = products;
}