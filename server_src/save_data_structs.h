#ifndef SAVE_DATA_STRUCTS_H
#define SAVE_DATA_STRUCTS_H

#include <string>
#include <vector>
#include <set>

#include "../common_src/item_types.h"
#include "../common_src/zone.h"
#include "../common_src/character_appearance.h"
#include "../common_src/animal_types.h"
#include "../common_src/bundle_types.h"

struct ItemSaveData {
    ItemType type;
    Quality quality;
    int quantity;
    int index;
};

struct DecorationSaveData {
    ZoneId zone;
    int x;
    int y;
    ItemType type;
};

struct ChestSaveData {
    ZoneId zone;
    int x;
    int y;
    std::vector<ItemSaveData> inventory;
};

struct PlayerSaveData {
    std::string name;
    CharacterAppearance appearance;
    float x;
    float y;
    int health;
    int energy;
    int coins;
    ZoneId zone;
    int bed_index;
    int selected_slot = 0;
    std::vector<ItemSaveData> inventory;
};

struct CropSaveData {
    ItemType type;

    int required_waterings;
    int growth_days;
    int regrowth_days;
    int tolerated_missed_waterings;

    int days_grown;
    int waterings_today;
    int last_watering_window;
    int missed_waterings;
    int watering_delay_minutes;
    int ready_days;

    bool ready_to_harvest;
};

struct FarmPlotSaveData {
    int x;
    int y;
    bool has_crop = false;
    CropSaveData crop{};
};

struct AnimalSaveData {
    int id;
    AnimalType type;

    int x;
    int y;

    int spawn_x;
    int spawn_y;

    int days_without_production;
    int pending_products;
};

struct FightSetSaveData {
    std::set<int> skeleton_levels;
    bool vampires_done = false;
    bool orcs_done = false;
    bool skull_done = false;
};

struct BundleDonationSaveData {
    BundleType bundle;
    ItemType item;
    int quantity;
};

struct CommunityCenterSaveData {
    std::vector<BundleDonationSaveData> donations;
    int donated_money = 0;
    FightSetSaveData fight;
    bool fight_reward_given = false;
};

struct GameSaveData {
    std::string game_code;
    std::string game_name;
    std::string owner_name;
    std::string world_name; 
    bool multiplayer;
    int day;
    std::vector<PlayerSaveData> players;
    std::vector<FarmPlotSaveData> farm_plots;
    std::vector<DecorationSaveData> decorations;
    std::vector<ChestSaveData> chests;
    std::vector<AnimalSaveData> animals;
    CommunityCenterSaveData community_center;
    int market_bonus_day = 0;
};

#endif
