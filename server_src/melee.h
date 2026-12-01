#ifndef MELEE_H
#define MELEE_H

#include "enemy.h"

struct MeleeParams {
    int damage;
    float move_speed;
    float attack_cooldown;
    float attack_range;
    float vision_range;
    float attack_windup;
};

struct MeleeState {
    float cooldown_left = 0.0f;
    float windup_left = 0.0f;
    bool in_range = false;
    // Ultimo lugar donde vio a un jugador y cuanto tiempo mas lo recuerda.
    float memory_left = 0.0f;
    float last_seen_x = 0.0f;
    float last_seen_y = 0.0f;
};

bool chase_and_attack(EnemyWorld& world, ZoneId zone, float& x, float& y,
                      const MeleeParams& params, MeleeState& state, float dt);

#endif
