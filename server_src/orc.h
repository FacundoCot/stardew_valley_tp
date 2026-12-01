#ifndef ORC_H
#define ORC_H

#include "enemy.h"
#include "melee.h"

class Orc : public Enemy {
private:
    EnemyStats stats;
    MeleeState melee;

public:
    Orc(ZoneId zone, float x, float y, const EnemyStats& enemy_stats);

    bool act(EnemyWorld& world, float dt) override;
    EnemyKind kind() const override;
};

#endif