#ifndef ANIMAL_H
#define ANIMAL_H

#include <optional>

#include "../common_src/item_types.h"
#include "../common_src/animal_types.h"
#include "../common_src/cell_pos.h"
#include "random.h"

class Animal {
private:
    CellPos position;
    CellPos spawn_position;
    float movement_cooldown = 2.0f;

protected:
    int pending_products = 0;
    int days_without_production = 0;

public:
    explicit Animal(CellPos position);

    virtual void advance_day() = 0;
    virtual AnimalType get_type() const = 0;
    virtual ItemType get_product() const = 0;

    bool has_product() const;
    bool collect();

    CellPos get_position() const;

    std::optional<CellPos> next_position(float dt, Random& rng);
    void move_to(CellPos new_position);

    CellPos get_spawn_position() const;
    int get_pending_products() const;
    int get_days_without_production() const;
    void prepare_product();

    void restore_state(CellPos pos, int days, int products);

    virtual ~Animal() = default;
};

#endif