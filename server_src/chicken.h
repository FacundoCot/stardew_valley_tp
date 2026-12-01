#ifndef CHICKEN_H
#define CHICKEN_H

#include "animal.h"

class Chicken : public Animal {
private:
    int production_days;

public:
    Chicken(CellPos position, int production_days);

    void advance_day() override;
    AnimalType get_type() const override;
    ItemType get_product() const override;
};

#endif