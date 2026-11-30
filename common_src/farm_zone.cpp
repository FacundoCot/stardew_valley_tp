#include "farm_zone.h"

#include <stdexcept>
#include <utility>

FarmZone::FarmZone(int width, int height, std::vector<Tile> tiles,
                   Rectangle cabin,
                   std::vector<Portal> portals):
        Zone(std::move(portals)),
        tile_grid(width, height, std::move(tiles)),
        cabin_position(cabin) {
    if (cabin.width < 1 || cabin.height < 1 || cabin.x < 0 ||
        cabin.y < 0 || cabin.x + cabin.width > width ||
        cabin.y + cabin.height > height) {
        throw std::invalid_argument("la cabania esta fuera de la grilla");
    }

    validate_portals(tile_grid);
    for (const Portal& portal : get_portals()) {
        if (portal.type != PortalType::DUNGEON_DOOR &&
            portal.type != PortalType::ROAD &&
            portal.type != PortalType::HOUSE_DOOR) {
            throw std::invalid_argument(
                "tipo de portal invalido para la granja");
        }
    }
}

ZoneId FarmZone::id() const {
    return ZoneId::FARM_ZONE;
}

int FarmZone::width() const {
    return tile_grid.width();
}

int FarmZone::height() const {
    return tile_grid.height();
}

bool FarmZone::is_walkable(float x, float y) const {
    return tile_grid.is_walkable(x, y);
}

const std::vector<Tile>& FarmZone::grid() const {
    return tile_grid.tiles_data();
}

Rectangle FarmZone::cabin() const {
    return cabin_position;
}

bool FarmZone::is_farmland(int column, int row) const {
    for (const StaticElement& element : get_static_elements()) {
        if (element.type == StaticElementType::FARMLAND &&
            element.cell.first == column && element.cell.second == row) {
            return true;
        }
    }
    return false;
}
