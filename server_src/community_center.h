#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <map>

#include "../common_src/bundle_types.h"
#include "../common_src/item_types.h"
#include "fight_set_tracker.h"
#include "save_data_structs.h"
#include "../common_src/messages.h"

class CommunityCenter {
private:
    using ItemAmounts = std::map<ItemType, int>;

    struct ItemBundle {
        ItemAmounts required;
        ItemAmounts donated;
    };

    std::map<BundleType, ItemBundle> bundles;
    FightSetTracker fight_sets;
    bool fight_reward_given = false;

    int donated_money = 0;
    static constexpr int REQUIRED_MONEY = 10000;

public:
    CommunityCenter();

    int accepted_quantity(BundleType bundle, ItemType type,
                          Quality quality, int requested) const;

    bool donate_item(BundleType bundle, ItemType type,
                     Quality quality, int quantity);

    bool item_set_done(BundleType bundle) const;

    int money_remaining() const;
    bool donate_money(int quantity);
    bool money_set_done() const;
    bool fight_set_done() const;

    void on_enemy_killed(const Enemy& enemy, int level);
    void on_player_entered_room(const std::string& player,
                                ZoneId room, bool has_skull);
    void on_player_hurt_by_enemy(const std::string& player);
    void on_player_left_room(const std::string& player);
    bool should_reward_fight() const;
    void mark_fight_reward_given();

    bool completed() const;

    bool complete_bundle(BundleType type);

    BundleState bundle_state(BundleType type) const;

    CommunityCenterSaveData get_save_data() const;
    void restore_save_data(const CommunityCenterSaveData& data);
};

#endif