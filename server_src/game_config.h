#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <map>
#include <string>

#include "../common_src/item_types.h"

struct MiningConfig {
    int energy_per_hit;
    std::map<ItemType, int> hits_required;
    int lapis_break_percent;
    int silver_herd_percent;
};

struct GameConfig {
    int initial_health;
    int initial_energy;
    int sword_damage;
    int max_players;
    int day_duration_seconds;
    MiningConfig mining;

    std::map<std::string, int> buy_prices;
    std::map<std::string, int> sell_prices;

    std::map<ItemType, int> crop_waterings;
    std::map<ItemType, int> crop_growth_days;
    std::map<ItemType, int> crop_regrowth_days;
    std::map<ItemType, int> crop_missed_water_tolerance;

    // Animales
    int cow_production_days;
    int chicken_production_days;
    int max_cows;
    int max_chickens;
    
    //energy costs
    int till_energy_cost;
    int plant_energy_cost;
    int water_energy_cost;
    int harvest_energy_cost;
    int milk_energy_cost;
    int collect_egg_energy_cost;
    int merchant_energy_cost;

    int quality_watering_minutes_per_point;
    int quality_missed_watering_penalty;
    int quality_harvest_minutes_per_point;

    int quality_luck_min_pct;
    int quality_luck_max_pct;

    int quality_good_threshold;
    int quality_excellent_threshold;
    int quality_incredible_threshold;
    int quality_perfect_threshold;

    int spike_period;
    int spike_active_time;
    int spike_damage;
    int flame_period;
    int flame_active_time;
    int flame_damage;
    int flame_max_length;

    static GameConfig load(const std::string& path);
};

#endif