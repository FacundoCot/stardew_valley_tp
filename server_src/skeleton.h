#ifndef SKELETON_H
#define SKELETON_H

#include "enemy.h"
#include "melee.h"

class Skeleton : public Enemy {
private:
    EnemyStats stats;
    float revive_time;
    MeleeState melee;

public:
    Skeleton(ZoneId zone, float x, float y, const EnemyStats& enemy_stats,
             float revive_time);

    bool act(EnemyWorld& world, float dt) override;
    EnemyKind kind() const override;

    void take_damage(int damage) override;
    bool should_be_removed() const override;
    bool is_visible() const override;
};

#endif