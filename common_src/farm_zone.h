#ifndef FARM_ZONE_H
#define FARM_ZONE_H

#include <vector>

#include "zone.h"

class FarmZone : public Zone {
private:
    TileGrid tile_grid;
    Rectangle cabin_position;

public:
    FarmZone(int width, int height, std::vector<Tile> tiles,
             Rectangle cabin,
             std::vector<Portal> portals = {});

    ZoneId id() const override;
    int width() const override;
    int height() const override;
    bool is_walkable(float x, float y) const override;

    const std::vector<Tile>& grid() const;
    bool is_farmland(int column, int row) const;
    Rectangle cabin() const;
};

#endif
