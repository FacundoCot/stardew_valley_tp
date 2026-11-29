#include "cow.h"

Cow::Cow(CellPos position, int production_days):
        Animal(position),
        production_days(production_days) {}

void Cow::advance_day() {
    if (has_product()) {
        return;
    }

    ++days_without_production;

    if (days_without_production >= production_days) {
        ++pending_products;
        days_without_production = 0;
    }
}

AnimalType Cow::get_type() const {
    return AnimalType::COW;
}

ItemType Cow::get_product() const {
    return ItemType::MILK;
}