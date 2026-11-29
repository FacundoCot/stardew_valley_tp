#ifndef TRAP_H
#define TRAP_H

#include <set>
#include <string>
#include <vector>

#include "../common_src/world.h"
#include "../common_src/zone.h"

enum class TrapKind { SPIKES, FLAME };
enum class FlameDirection { UP, DOWN, LEFT, RIGHT };

struct TrapTimings {
    float period;          // seconds of one full cycle
    float active_time;     // seconds the trap stays active in each cycle
    int damage;
    int max_flame_length;  // flame traps only
};

struct TrapCell {
    int x;
    int y;
};

// Cave trap. Its state depends only on the elapsed time.
// The server updates it on every tick and computes the damage.
class Trap {
private:
    ZoneId zone;
    TrapKind kind;
    int x;
    int y;
    TrapTimings timings;
    float timer;                    // position inside the current cycle
    bool active = false;
    std::vector<TrapCell> hazard;   // cells that deal damage, fixed at creation
    std::set<std::string> hit_this_activation;

public:
    // SPIKES ignore direction. FLAME starts at (x, y) and extends in
    // direction through walkable cells until it hits a wall or max length.
    Trap(ZoneId zone, TrapKind kind, int x, int y, FlameDirection direction,
         const TrapTimings& timings, float phase, const World& world);

    void update(float dt);
    bool is_active() const { return active; }
    bool covers(int cell_x, int cell_y) const;

    // Returns true only the first time this player is hit during the
    // current activation.
    bool register_hit(const std::string& player_name);

    ZoneId get_zone() const { return zone; }
    TrapKind get_kind() const { return kind; }
    int get_x() const { return x; }
    int get_y() const { return y; }
    const std::vector<TrapCell>& get_hazard() const { return hazard; }
    int get_damage() const { return timings.damage; }
};

#endif