#ifndef MINING_RULES_H
#define MINING_RULES_H

#include <optional>

#include "../common_src/zone.h"
#include "game_config.h"
#include "random.h"

class MiningRules {
private:
    const MiningConfig mining;

public:
    explicit MiningRules(const MiningConfig& mining_config);

    static bool is_ore_element(StaticElementType type);
    static std::optional<ItemType> item_for_element(StaticElementType type);

    int hits_required(ItemType item) const;
    int energy_per_hit() const;
    bool roll_lapis_break(Random& rng) const;
    bool roll_silver_herd(Random& rng) const;
};

#endif
