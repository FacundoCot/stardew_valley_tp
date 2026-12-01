#include "enemy_spawner.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../common_src/cave_level.h"
#include "orc.h"
#include "skeleton.h"
#include "skull.h"
#include "vampire.h"

namespace {
enum class SpawnCategory {
    ORC,
    VAMPIRE_PAIR,
    SKELETON,
    SKULL
};

EnemyStats stats(const EnemyTypeConfig& c) {
    return {c.max_health, c.damage, c.speed, c.attack_cooldown, c.attack_range,
            c.vision_range, c.attack_windup};
}

// Devuelve hasta count celdas libres y distintas cerca del ancla. Si no
// alcanzan para el minimo se amplia la busqueda; si aun asi faltan, queda vacio.
std::vector<std::pair<float, float>> group_positions(
        const CaveLevel& level, const std::pair<float, float>& anchor,
        const std::vector<std::pair<float, float>>& spawn_points,
        int min_count, int count, Random& rng,
        const std::function<bool(int, int)>& is_blocked) {
    constexpr int SPAWN_SEARCH_RADIUS = 2;
    constexpr int SPAWN_SEARCH_RADIUS_MAX = 4;
    const int anchor_x = static_cast<int>(std::floor(anchor.first));
    const int anchor_y = static_cast<int>(std::floor(anchor.second));

    std::vector<std::pair<float, float>> candidates;
    for (int radius = SPAWN_SEARCH_RADIUS; radius <= SPAWN_SEARCH_RADIUS_MAX;
         ++radius) {
        candidates.clear();
        for (int y = anchor_y - radius; y <= anchor_y + radius; ++y) {
            for (int x = anchor_x - radius; x <= anchor_x + radius; ++x) {
                const std::pair<float, float> position{
                    static_cast<float>(x) + 0.5f,
                    static_cast<float>(y) + 0.5f
                };
                bool is_other_spawn = false;
                for (const auto& spawn : spawn_points) {
                    if (static_cast<int>(std::floor(spawn.first)) == x &&
                        static_cast<int>(std::floor(spawn.second)) == y &&
                        (x != anchor_x || y != anchor_y)) {
                        is_other_spawn = true;
                        break;
                    }
                }
                if (!is_other_spawn && !is_blocked(x, y) &&
                    level.is_walkable(position.first, position.second) &&
                    !level.portal_at(position.first, position.second)) {
                    candidates.push_back(position);
                }
            }
        }
        if (static_cast<int>(candidates.size()) >= min_count) {
            break;
        }
    }
    if (static_cast<int>(candidates.size()) < min_count) {
        return {};
    }

    rng.shuffle(candidates.begin(), candidates.end());
    if (static_cast<int>(candidates.size()) > count) {
        candidates.resize(static_cast<size_t>(count));
    }
    return candidates;
}
}

std::vector<std::unique_ptr<Enemy>> EnemySpawner::populate(
    ZoneId zone, const CaveLevel& level,
    const std::function<bool(int, int)>& is_blocked) {
    if (config.skulls_per_level > 1) {
        throw std::invalid_argument(
            "spawn.calaveras_por_nivel no puede superar 1");
    }
    const auto& points = level.enemy_spawns();
    if (points.empty()) {
        return {};
    }

    // A lo sumo un grupo de orcos por nivel, y puede no haber ninguno. El resto
    // de los puntos se reparte entre los demas tipos; si sobran quedan vacios.
    std::vector<SpawnCategory> categories;
    const int vampire_pairs = rng.range(config.vampire_pairs_min,
                                        config.vampire_pairs_max);
    for (int i = 0; i < vampire_pairs; ++i) {
        categories.push_back(SpawnCategory::VAMPIRE_PAIR);
    }
    const int skeleton_count = rng.range(config.skeletons_min,
                                         config.skeletons_max);
    const size_t skeleton_sites =
        std::min(static_cast<size_t>(skeleton_count), points.size());
    for (size_t i = 0; i < skeleton_sites; ++i) {
        categories.push_back(SpawnCategory::SKELETON);
    }
    if (config.skulls_per_level == 1) {
        categories.push_back(SpawnCategory::SKULL);
    }
    rng.shuffle(categories.begin(), categories.end());

    const bool has_orcs = rng.next01() < config.orc_group_probability;
    const size_t other_slots = points.size() - (has_orcs ? 1 : 0);
    if (categories.size() > other_slots) {
        categories.resize(other_slots);
    }
    if (has_orcs) {
        categories.push_back(SpawnCategory::ORC);
        rng.shuffle(categories.begin(), categories.end());
    }

    std::vector<size_t> point_order(points.size());
    for (size_t i = 0; i < point_order.size(); ++i) {
        point_order[i] = i;
    }
    rng.shuffle(point_order.begin(), point_order.end());

    std::vector<std::unique_ptr<Enemy>> result;
    const auto blocked = [&](int x, int y) {
        if (is_blocked(x, y)) {
            return true;
        }
        return std::any_of(result.begin(), result.end(), [&](const auto& enemy) {
            return static_cast<int>(std::floor(enemy->get_x())) == x &&
                   static_cast<int>(std::floor(enemy->get_y())) == y;
        });
    };
    // Los enemigos individuales van en su punto; si esta ocupado, al lado.
    const auto single_position = [&](const std::pair<float, float>& anchor) {
        if (!blocked(static_cast<int>(std::floor(anchor.first)),
                     static_cast<int>(std::floor(anchor.second)))) {
            return std::vector<std::pair<float, float>>{anchor};
        }
        return group_positions(level, anchor, points, 1, 1, rng, blocked);
    };

    for (size_t i = 0; i < categories.size(); ++i) {
        const auto& anchor = points[point_order[i]];
        switch (categories[i]) {
            case SpawnCategory::ORC: {
                const int count = rng.range(config.orc_group_min,
                                            config.orc_group_max);
                const auto positions = group_positions(
                    level, anchor, points, config.orc_group_min, count, rng,
                    blocked);
                const int group_id = next_group_id++;
                for (const auto& position : positions) {
                    auto enemy = std::make_unique<Orc>(
                        zone, position.first, position.second, stats(config.orc));
                    enemy->set_group_id(group_id);
                    result.push_back(std::move(enemy));
                }
                break;
            }
            case SpawnCategory::VAMPIRE_PAIR: {
                const auto positions = group_positions(
                    level, anchor, points, 2, 2, rng, blocked);
                if (positions.empty()) {
                    break;
                }
                auto female = std::make_unique<Vampire>(
                    zone, positions[0].first, positions[0].second,
                    stats(config.female_vampire), true);
                auto male = std::make_unique<Vampire>(
                    zone, positions[1].first, positions[1].second,
                    stats(config.male_vampire), false);
                female->set_frenzy_multiplier(config.frenzy_multiplier);
                male->set_frenzy_multiplier(config.frenzy_multiplier);
                const int group_id = next_group_id++;
                female->set_group_id(group_id);
                male->set_group_id(group_id);
                result.push_back(std::move(female));
                result.push_back(std::move(male));
                break;
            }
            case SpawnCategory::SKELETON:
                for (const auto& position : single_position(anchor)) {
                    result.push_back(std::make_unique<Skeleton>(
                        zone, position.first, position.second,
                        stats(config.skeleton), config.skeleton_revive_seconds));
                }
                break;
            case SpawnCategory::SKULL:
                for (const auto& position : single_position(anchor)) {
                    result.push_back(std::make_unique<Skull>(
                        zone, position.first, position.second,
                        rng.range(0, 1) == 1, config.skull));
                }
                break;
        }
    }
    return result;
}

std::vector<std::unique_ptr<Enemy>> EnemySpawner::spawn_orc_herd(
        ZoneId zone, const CaveLevel& level,
        std::pair<float, float> anchor,
        const std::function<bool(int, int)>& is_blocked) {
    const int count = rng.range(config.orc_group_min, config.orc_group_max);
    const auto positions = group_positions(
        level, anchor, level.enemy_spawns(), config.orc_group_min, count,
        rng, is_blocked);

    std::vector<std::unique_ptr<Enemy>> result;
    if (positions.empty()) {
        return result;
    }

    const int group_id = next_group_id++;
    result.reserve(positions.size());
    for (const auto& position : positions) {
        auto enemy = std::make_unique<Orc>(
            zone, position.first, position.second, stats(config.orc));
        enemy->set_group_id(group_id);
        result.push_back(std::move(enemy));
    }
    return result;
}
