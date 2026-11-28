#include "chicken.h"

Chicken::Chicken(CellPos position, int production_days):
        Animal(position),
        production_days(production_days) {}

void Chicken::advance_day() {
    ++days_without_production;

    if (days_without_production >= production_days) {
        ++pending_products;
        days_without_production = 0;
    }
}

AnimalType Chicken::get_type() const {
    return AnimalType::CHICKEN;
}

ItemType Chicken::get_product() const {
    return ItemType::EGG;
}