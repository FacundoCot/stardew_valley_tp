#ifndef COW_H
#define COW_H

#include "animal.h"

class Cow : public Animal {
private:
    int production_days;

public:
    Cow(CellPos position, int production_days);

    void advance_day() override;
    AnimalType get_type() const override;
    ItemType get_product() const override;
};

#endif