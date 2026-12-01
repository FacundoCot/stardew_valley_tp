#ifndef ENEMY_SPAWNER_H
#define ENEMY_SPAWNER_H

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "enemy_config.h"
#include "enemy.h"
#include "random.h"

class CaveLevel;

class EnemySpawner {
private:
    Random& rng;
    const EnemyConfig& config;
    int next_group_id = 1;  // no se reinicia entre salas ni entre llamadas

public:
    EnemySpawner(Random& rng, const EnemyConfig& config): rng(rng), config(config) {}
    std::vector<std::unique_ptr<Enemy>> populate(ZoneId zone, const CaveLevel& level,
                                                  const std::function<bool(int, int)>& is_blocked);
    std::vector<std::unique_ptr<Enemy>> spawn_orc_herd(
        ZoneId zone, const CaveLevel& level,
        std::pair<float, float> anchor,
        const std::function<bool(int, int)>& is_blocked);
};

#endif
