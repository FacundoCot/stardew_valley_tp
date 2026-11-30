#include "fight_set_tracker.h"

#include "vampire.h"

void FightSetTracker::on_enemy_killed(const Enemy& enemy, int level) {
    if (enemy.kind() == EnemyKind::SKELETON) {
        progress.skeleton_levels.insert(level);
    }

    if (enemy.kind() == EnemyKind::VAMPIRE) {
        const auto* vampire = dynamic_cast<const Vampire*>(&enemy);

        if (vampire != nullptr) {
            auto& sexes = vampire_sexes[enemy.get_group_id()];

            sexes.insert(vampire->is_female());

            if (sexes.size() == 2) {
                progress.vampires_done = true;
            }
        }
    }

    if (enemy.kind() == EnemyKind::ORC) {
        ++orc_groups[enemy.get_group_id()];

        if (orc_groups[enemy.get_group_id()] >= 4) {
            progress.orcs_done = true;
        }
    }
}

void FightSetTracker::on_player_entered_room(const std::string& player, ZoneId room,
                                             bool has_skull) {
    presence[player] = Presence{room, has_skull, false};
}

void FightSetTracker::on_player_hurt_by_enemy(const std::string& player) {
    auto it = presence.find(player);
    if (it != presence.end() && it->second.has_skull) {
        it->second.hurt = true;
    }
}

void FightSetTracker::on_player_left_room(const std::string& player) {
    auto it = presence.find(player);
    if (it == presence.end()) {
        return;
    }
    if (it->second.has_skull && !it->second.hurt) {
        progress.skull_done = true;
    }
    presence.erase(it);
}

bool FightSetTracker::skeleton_set_done() const {
    for (int level : progress.skeleton_levels) {
        if (progress.skeleton_levels.count(level + 1) &&
            progress.skeleton_levels.count(level + 2)) {
            return true;
        }
    }

    return false;
}

bool FightSetTracker::vampire_set_done() const {
    return progress.vampires_done;
}

bool FightSetTracker::orc_set_done() const {
    return progress.orcs_done;
}

bool FightSetTracker::skull_set_done() const {
    return progress.skull_done;
}

FightSetSaveData FightSetTracker::get_save_data() const {
    return progress;
}

void FightSetTracker::restore_save_data(const FightSetSaveData& data) {
    progress = data;

    presence.clear();
    vampire_sexes.clear();
    orc_groups.clear();
}

void FightSetTracker::complete_all() {
    progress.skeleton_levels.insert(1);
    progress.skeleton_levels.insert(2);
    progress.skeleton_levels.insert(3);

    progress.vampires_done = true;
    progress.orcs_done = true;
    progress.skull_done = true;
}