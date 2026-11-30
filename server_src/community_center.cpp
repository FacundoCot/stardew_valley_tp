#include "community_center.h"

#include <algorithm>
#include <stdexcept>

CommunityCenter::CommunityCenter() {
    bundles[BundleType::CROPS].required = {
        {ItemType::STRAWBERRY, 3},
        {ItemType::ONION, 3},
        {ItemType::POTATO, 3},
        {ItemType::PUMPKIN, 3}
    };

    bundles[BundleType::METALS].required = {
        {ItemType::COAL, 10},
        {ItemType::LAPIS_LAZULI, 7},
        {ItemType::SILVER, 5},
        {ItemType::GOLD, 3}
    };

    bundles[BundleType::ANIMALS].required = {
        {ItemType::MILK, 5},
        {ItemType::EGG, 10}
    };

    for (auto& [type, bundle] : bundles) {
        for (const auto& [item, quantity] : bundle.required) {
            bundle.donated.emplace(item, 0);
        }
    }
}

int CommunityCenter::accepted_quantity(
        BundleType bundle, ItemType type,
        Quality quality, int requested) const {

    if (requested <= 0) {
        return 0;
    }

    if (bundle == BundleType::CROPS &&
        quality != Quality::INCREDIBLE &&
        quality != Quality::PERFECT) {
        return 0;
    }

    auto it = bundles.find(bundle);

    if (it == bundles.end()) {
        return 0;
    }

    const auto& data = it->second;

    auto required = data.required.find(type);

    if (required == data.required.end()) {
        return 0;
    }

    int remaining = required->second - data.donated.at(type);

    return std::min(requested, remaining);
}

bool CommunityCenter::donate_item(
        BundleType bundle, ItemType type,
        Quality quality, int quantity) {

    if (quantity <= 0 ||
        accepted_quantity(bundle, type, quality, quantity) != quantity) {
        return false;
    }

    bundles.at(bundle).donated.at(type) += quantity;

    return true;
}

bool CommunityCenter::item_set_done(BundleType bundle) const {
    auto it = bundles.find(bundle);

    if (it == bundles.end()) {
        return false;
    }

    const auto& data = it->second;

    for (const auto& [type, quantity] : data.required) {
        if (data.donated.at(type) < quantity) {
            return false;
        }
    }

    return true;
}

int CommunityCenter::money_remaining() const {
    return REQUIRED_MONEY - donated_money;
}

bool CommunityCenter::donate_money(int quantity) {
    if (quantity <= 0 || quantity > money_remaining()) {
        return false;
    }

    donated_money += quantity;

    return true;
}

bool CommunityCenter::money_set_done() const {
    return money_remaining() == 0;
}

void CommunityCenter::on_enemy_killed(const Enemy& enemy, int level) {
    fight_sets.on_enemy_killed(enemy, level);
}

void CommunityCenter::on_player_entered_room(
        const std::string& player, ZoneId room,
        bool has_skull) {
    fight_sets.on_player_entered_room(player, room, has_skull);
}

void CommunityCenter::on_player_hurt_by_enemy(
        const std::string& player) {
    fight_sets.on_player_hurt_by_enemy(player);
}

void CommunityCenter::on_player_left_room(
        const std::string& player) {
    fight_sets.on_player_left_room(player);
}

bool CommunityCenter::fight_set_done() const {
    return fight_sets.skeleton_set_done() &&
           fight_sets.vampire_set_done() &&
           fight_sets.orc_set_done() &&
           fight_sets.skull_set_done();
}

bool CommunityCenter::completed() const {
    return item_set_done(BundleType::CROPS) &&
           item_set_done(BundleType::METALS) &&
           item_set_done(BundleType::ANIMALS) &&
           fight_set_done() &&
           money_set_done();
}

bool CommunityCenter::should_reward_fight() const {
    return fight_set_done() && !fight_reward_given;
}

void CommunityCenter::mark_fight_reward_given() {
    fight_reward_given = true;
}

CommunityCenterSaveData CommunityCenter::get_save_data() const {
    CommunityCenterSaveData data;

    for (const auto& [type, bundle] : bundles) {
        for (const auto& [item, quantity] : bundle.donated) {
            if (quantity > 0) {
                data.donations.push_back({
                    type,
                    item,
                    quantity
                });
            }
        }
    }

    data.donated_money = donated_money;
    data.fight = fight_sets.get_save_data();
    data.fight_reward_given = fight_reward_given;

    return data;
}

void CommunityCenter::restore_save_data(
        const CommunityCenterSaveData& data) {

    *this = CommunityCenter{};

    for (const auto& saved : data.donations) {
        auto& bundle = bundles.at(saved.bundle);

        if (saved.quantity < 0 ||
            saved.quantity > bundle.required.at(saved.item)) {
            throw std::runtime_error("Donacion guardada invalida");
        }

        bundle.donated.at(saved.item) = saved.quantity;
    }

    if (data.donated_money < 0 ||
        data.donated_money > REQUIRED_MONEY) {
        throw std::runtime_error("Dinero donado invalido");
    }

    donated_money = data.donated_money;
    fight_sets.restore_save_data(data.fight);
    fight_reward_given = data.fight_reward_given;
}

BundleState CommunityCenter::bundle_state(BundleType type) const {
    BundleState state{};
    state.type = type;

    if (type == BundleType::MONEY) {
        state.required_money = REQUIRED_MONEY;
        state.donated_money = donated_money;
        state.completed = money_set_done();

        return state;
    }

    if (type == BundleType::FIGHT) {
        state.fight.skeletons_done = fight_sets.skeleton_set_done();
        state.fight.vampires_done = fight_sets.vampire_set_done();
        state.fight.orcs_done = fight_sets.orc_set_done();
        state.fight.skull_done = fight_sets.skull_set_done();

        state.completed = fight_set_done();

        return state;
    }

    const auto& bundle = bundles.at(type);

    for (const auto& [item, required] : bundle.required) {
        state.items.push_back({
            item,
            required,
            bundle.donated.at(item)
        });
    }

    state.completed = item_set_done(type);

    return state;
}

bool CommunityCenter::complete_bundle(BundleType type) {
    if (type == BundleType::FIGHT) {
        if (fight_set_done()) {
            return false;
        }

        fight_sets.complete_all();
        return true;
    }

    if (type == BundleType::MONEY) {
        if (money_set_done()) {
            return false;
        }

        donated_money = REQUIRED_MONEY;
        return true;
    }

    auto it = bundles.find(type);

    if (it == bundles.end() || item_set_done(type)) {
        return false;
    }

    it->second.donated = it->second.required;

    return true;
}