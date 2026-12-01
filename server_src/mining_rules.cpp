#include "mining_rules.h"

MiningRules::MiningRules(const MiningConfig& mining_config):
        mining(mining_config) {}

bool MiningRules::is_ore_element(StaticElementType type) {
    switch (type) {
        case StaticElementType::ORE_COAL:
        case StaticElementType::ORE_LAPIS:
        case StaticElementType::ORE_SILVER:
        case StaticElementType::ORE_GOLD:
            return true;
        default:
            return false;
    }
}

std::optional<ItemType> MiningRules::item_for_element(
        StaticElementType type) {
    switch (type) {
        case StaticElementType::ORE_COAL: return ItemType::COAL;
        case StaticElementType::ORE_LAPIS: return ItemType::LAPIS_LAZULI;
        case StaticElementType::ORE_SILVER: return ItemType::SILVER;
        case StaticElementType::ORE_GOLD: return ItemType::GOLD;
        default: return std::nullopt;
    }
}

int MiningRules::hits_required(ItemType item) const {
    return mining.hits_required.at(item);
}

int MiningRules::energy_per_hit() const {
    return mining.energy_per_hit;
}

bool MiningRules::roll_lapis_break(Random& rng) const {
    return mining.lapis_break_percent > 0 &&
           rng.range(1, 100) <= mining.lapis_break_percent;
}

bool MiningRules::roll_silver_herd(Random& rng) const {
    return mining.silver_herd_percent > 0 &&
           rng.range(1, 100) <= mining.silver_herd_percent;
}
