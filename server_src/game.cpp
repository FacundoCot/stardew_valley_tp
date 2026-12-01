#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "chicken.h"
#include "common_src/village_zone.h"
#include "cow.h"
#include "vampire.h"
#include <iostream>

namespace {
const float PLAYER_STEP = 1.0f;
const float PLAYER_ATTACK_RANGE = 2.0f;

bool apply_health(Player &player, int health, int max_health) {
  int new_life = health;
  if (new_life < 0)
    new_life = 0;
  if (new_life > max_health)
    new_life = max_health;

  if (new_life == player.health) {
    return false;
  }
  player.health = new_life;
  player.unconscious = (new_life == 0);
  return true;
}
} // namespace

uint32_t Game::get_initial_coins() const {
  // para que cambie en cada ejecucion
  srand(time(nullptr));

  // Generar número aleatorio entre 0 y 100
  return static_cast<uint32_t>(rand() % 101);
}

Game::Game(std::shared_ptr<const World> world_param,
           const GameConfig& config_param,
           const EnemyConfig& enemy_config_param):
        world(std::move(world_param)),
        config(config_param),
        mining(config.mining),
        enemy_config(enemy_config_param),
        item_catalog(config),
        clock(1, config.day_duration_seconds),
        rng(std::random_device{}()),
        drop_table(enemy_config),
        spawner(rng, enemy_config),
        max_health(config_param.initial_health),
        max_energy(config_param.initial_energy) {
    if (world == nullptr) {
        throw std::invalid_argument("el mundo no puede ser nulo");
    }
    for (int level = 1; level <= 10; ++level) {
        const ZoneId zone_id{ZoneId::Kind::CAVE_LEVEL, level};
        const auto cave = world->zone(zone_id);
        if (!cave) {
            continue;
        }
        for (const StaticElement& element : cave->get_static_elements()) {
            if (MiningRules::is_ore_element(element.type)) {
                ore_index.emplace(
                    ObjectPos{zone_id, element.cell.first, element.cell.second},
                    element.type);
            }
        }
    }

    farm = std::dynamic_pointer_cast<const FarmZone>(
        world->zone(ZoneId::FARM_ZONE));
    if (farm == nullptr) {
        throw std::invalid_argument("el mundo tiene que tener granja");
    }

    create_traps();
    create_abandoned_chests();
    house = std::dynamic_pointer_cast<const InteriorZone>(
        world->zone(ZoneId::HOUSE_ZONE));
    if (house == nullptr) {
        throw std::invalid_argument("el mundo tiene que tener casa");
    }
    if (house->beds().size() != 1) {
        throw std::invalid_argument("la casa debe tener exactamente una cama");
    }
    const auto [bed_x, bed_y] = house->bed_position(0);
    shared_bed_position = {
        std::floor(bed_x) + 0.5f,
        std::floor(bed_y) + 0.5f
    };
    if (!house->is_walkable(shared_bed_position.first, shared_bed_position.second)) {
        throw std::invalid_argument("la cama debe estar sobre un tile caminable");
    }

    //inicializo los comerciantes
    merchants.emplace(MerchantType::PIERRE, std::make_unique<Pierre>(item_catalog));
    merchants.emplace(MerchantType::CLINT, std::make_unique<Clint>(item_catalog));
    merchants.emplace(MerchantType::ROBIN, std::make_unique<Robin>(item_catalog, clock.get_day()));
    merchants.emplace(MerchantType::MARNIE, std::make_unique<Marnie>(item_catalog));
}

bool Game::add_player_unlocked(int client_id, const std::string &player_name,
                               ZoneId zone, float x, float y,
                               const CharacterAppearance &appearance) {
  if (connected_clients.count(client_id) > 0) {
    return false;
  }

  for (const auto &[id, name] : connected_clients) {
    if (name == player_name) {
      return false;
    }
  }

  if (players.count(player_name) == 0) {
    if (!world->is_walkable(zone, x, y)) {
      return false;
    }
    
    // Verifico que haya lugar para un nuevo jugador.
    if (players.size() >= static_cast<std::size_t>(config.max_players)) {
        return false;
    } 
    
    Player player(x, y, max_health, max_energy, get_initial_coins(), zone,
                  appearance);

    player.inventory.add_item(Item(ItemType::SWORD, Quality::BASE), 1);
    player.inventory.add_item(Item(ItemType::PICKAXE, Quality::BASE), 1);
    player.inventory.add_item(Item(ItemType::SHOVEL, Quality::BASE), 1);
    player.inventory.add_item(Item(ItemType::WATERING_CAN, Quality::BASE), 1);

    players.emplace(player_name, player);
  }

  connected_clients[client_id] = player_name;
  return true;
}

bool Game::add_player_auto(int client_id, const std::string &player_name,
                           const CharacterAppearance &appearance) {
  std::lock_guard<std::mutex> lock(mtx);

  return add_player_unlocked(client_id, player_name, ZoneId::HOUSE_ZONE,
                             shared_bed_position.first,
                             shared_bed_position.second, appearance);
}

bool Game::is_multiplayer() const {
  std::lock_guard<std::mutex> lock(mtx);
  return multiplayer_enabled;
}

bool Game::enable_multiplayer() {
  std::lock_guard<std::mutex> lock(mtx);
  if (multiplayer_enabled)
    return false;
  multiplayer_enabled = true;
  return true;
}

// Transporta al jugador a la zona de destino del portal.
// Gestiona la generacion de enemigos y las notificaciones
// al centro comunitario.
// Requiere que el mutex del juego este adquirido.
void Game::traverse_portal_unlocked(const std::string& name, Player& player,
                                    const Portal& portal) {
    const ZoneId old_zone = player.zone;

    if (old_zone.kind == ZoneId::Kind::CAVE_LEVEL) {
        community_center.on_player_left_room(name);
        reward_fight_unlocked();
    }

    player.zone = portal.destination;
    player.x = portal.arrival.first;
    player.y = portal.arrival.second;

    if (portal.destination.kind == ZoneId::Kind::CAVE_LEVEL) {
        const ZoneId room = portal.destination;

        const bool occupied =
            std::any_of(connected_clients.begin(), connected_clients.end(),
                        [&](const auto& client) {
                            if (client.second == name) {
                                return false;
                            }

                            const auto connected_player =
                                players.find(client.second);

                            return connected_player != players.end() &&
                                   connected_player->second.zone == room;
                        });

        if (!occupied) {
            enemies.erase(
                std::remove_if(enemies.begin(), enemies.end(),
                               [&](const std::unique_ptr<Enemy>& enemy) {
                                   return enemy->get_zone() == room;
                               }),
                enemies.end());

            projectiles.erase(
                std::remove_if(projectiles.begin(), projectiles.end(),
                               [&](const std::unique_ptr<Projectile>& projectile) {
                                   return projectile->get_spec().zone == room;
                               }),
                projectiles.end());

            auto cave =
                std::dynamic_pointer_cast<const CaveLevel>(world->zone(room));

            if (cave) {
                auto spawned = spawner.populate(
                    room, *cave, [this, room](int x, int y) {
                        return spawn_blocked_unlocked(room, x, y);
                    });

                for (auto& enemy : spawned) {
                    enemies.push_back(std::move(enemy));
                }
            }
        }

        const bool has_skull =
            std::any_of(enemies.begin(), enemies.end(),
                        [&](const std::unique_ptr<Enemy>& enemy) {
                            return enemy->get_zone() == room &&
                                   enemy->kind() == EnemyKind::SKULL;
                        });

        community_center.on_player_entered_room(name, room, has_skull);
    }
}

// Desplaza al jugador en pequenos pasos, verificando colisiones
// con el terreno, objetos colocados y portales.
// Devuelve MOVED si se desplazo, BLOCKED si no pudo moverse
// o TRANSPORTED si atraveso un portal.
// Requiere que el mutex del juego este adquirido.
Game::MovementResult Game::move_player_unlocked(const std::string &name,
                                                Player &player, float new_x,
                                                float new_y) {
  const float dx = new_x - player.x;
  const float dy = new_y - player.y;
  const float distance = std::max(std::fabs(dx), std::fabs(dy));
  const int steps = std::max(1, static_cast<int>(std::ceil(distance / 0.25f)));
  bool moved_any = false;
  // starting point of this call: every sub-step is measured from here,
  // not from the position updated by the previous sub-step
  const float start_x = player.x;
  const float start_y = player.y;

  for (int i = 1; i <= steps; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    const float step_x = start_x + dx * t;
    const float step_y = start_y + dy * t;

    const auto portal = world->portal_at(player.zone, step_x, step_y);
    if (portal.has_value()) {
      traverse_portal_unlocked(name, player, *portal);
      return MovementResult::TRANSPORTED;
    }

    if (!world->is_walkable(player.zone, step_x, step_y)) {
      return moved_any ? MovementResult::MOVED : MovementResult::BLOCKED;
    }

    const ObjectPos pos{player.zone, static_cast<int>(step_x),
                        static_cast<int>(step_y)};

    if (has_placed_object_unlocked(pos)) {
      return moved_any ? MovementResult::MOVED : MovementResult::BLOCKED;
    }

    if (is_live_ore_unlocked(pos)) {
      return moved_any ? MovementResult::MOVED : MovementResult::BLOCKED;
    }

    // apply this sub-step; if a later one hits a wall, we stay here
    player.x = step_x;
    player.y = step_y;
    moved_any = true;
  }
  player.x = new_x;
  player.y = new_y;
  return MovementResult::MOVED;
}

bool Game::move_player(int client_id, Direction direction) {
  std::lock_guard<std::mutex> lock(mtx);
  // si el dia termino no hay que moverse
  if (clock.is_finished()) {
    return false;
  }
  auto client_iterator = connected_clients.find(client_id);
  if (client_iterator == connected_clients.end()) {
    return false;
  }

  auto player_iterator = players.find(client_iterator->second);
  if (player_iterator == players.end()) {
    return false;
  }

  Player &player = player_iterator->second;
  if (player.unconscious) {
    return false;
  }

  float step = PLAYER_STEP;
  if (player.energy * 10 <= max_energy) {
    step = PLAYER_STEP / 2.0f;
  }

  float new_x = player.x;
  float new_y = player.y;
  switch (direction) {
  case Direction::UP:
    new_y -= step;
    break;
  case Direction::DOWN:
    new_y += step;
    break;
  case Direction::LEFT:
    new_x -= step;
    break;
  case Direction::RIGHT:
    new_x += step;
    break;
  case Direction::DEFAULT:
    return false;
  }

  player.facing = direction;

  if (move_player_unlocked(client_iterator->second, player, new_x, new_y) ==
      MovementResult::BLOCKED) {
    return false;
  }

  if (player.active_merchant &&
      !near_merchant_unlocked(player, *player.active_merchant)) {
    player.active_merchant.reset();
  }

  check_day_end_unlocked();

  return true;
}

bool Game::remove_player(int client_id) {
  std::lock_guard<std::mutex> lock(mtx);
  // elimino de ready para el dia sig
  ready_clients.erase(client_id);
  open_bundles.erase(client_id);

  // elimino su active_merchant
  auto client_it = connected_clients.find(client_id);
  if (client_it != connected_clients.end()) {
    community_center.on_player_left_room(client_it->second);
    auto player_it = players.find(client_it->second);

    if (player_it != players.end()) {
      player_it->second.active_merchant.reset();
    }
  }

  const bool removed = connected_clients.erase(client_id) > 0;

  if (removed) {
    check_day_end_unlocked();
  }
  return removed;
}

bool Game::is_empty() const {
  std::lock_guard<std::mutex> lock(mtx);

  return connected_clients.empty();
}

std::vector<int> Game::player_ids() const {
  std::lock_guard<std::mutex> lock(mtx);

  std::vector<int> ids;
  ids.reserve(connected_clients.size());

  for (const auto &[id, player_name] : connected_clients) {
    ids.push_back(id);
  }
  return ids;
}

std::vector<PlayerState> Game::snapshot(ZoneId zone,
                                        const std::string &self_name) const {
  std::vector<PlayerState> state;

  for (const auto &[id, name] : connected_clients) {
    const Player &player = players.at(name);

    if (name != self_name && player.zone == zone) {
      state.push_back(PlayerState{
          name, player.x, player.y, player.health, max_health, player.energy,
          max_energy, player.unconscious, player.appearance, player.facing});
    }
  }
  return state;
}

std::vector<MapPlayerState> Game::map_snapshot() const {
  std::vector<MapPlayerState> state;

  for (const auto &[id, name] : connected_clients) {
    const Player &player = players.at(name);

    state.push_back(MapPlayerState{name, player.x, player.y, player.zone});
  }

  return state;
}

Queue<std::shared_ptr<ClientAction>> &Game::get_actions_queue() {
  return actions;
}

std::shared_ptr<const World> Game::get_world() const { return world; }

// --- Helpers sin lock (se llaman con mtx tomado) ---

bool Game::damage_player_unlocked(const std::string& player_name, int amount) {
    if (amount <= 0) {
        return false;
    }
    if (!is_connected_unlocked(player_name)) {
        return false;
    }
    auto it = players.find(player_name);
    if (it == players.end() || it->second.unconscious) {
        return false;
    }
    const bool changed = apply_health(it->second, it->second.health - amount,
                                      max_health);
    if (changed) community_center.on_player_hurt_by_enemy(player_name);
    check_day_end_unlocked();

  return changed;
}

// Busca al jugador mas cercano que se pueda ver desde (x, y): dentro de
// max_distance y sin paredes en el medio.
bool Game::visible_player_unlocked(ZoneId zone, float x, float y,
                                   float max_distance,
                                   EnemyWorld::Target &target) const {
  bool found = false;
  float best_distance = max_distance;

  for (const auto &[client_id, name] : connected_clients) {
    const Player &player = players.at(name);
    if (player.unconscious || player.zone != zone) {
      continue;
    }
    const float distance = std::hypot(player.x - x, player.y - y);
    if (distance <= best_distance &&
        line_of_sight_unlocked(zone, x, y, player.x, player.y)) {
      found = true;
      best_distance = distance;
      target = EnemyWorld::Target{name, player.x, player.y};
    }
  }
  return found;
}

bool Game::line_of_sight_unlocked(ZoneId zone, float x1, float y1, float x2,
                                  float y2) const {
  const float SAMPLE_STEP = 0.1f;
  const float distance = std::hypot(x2 - x1, y2 - y1);
  const int samples = static_cast<int>(std::ceil(distance / SAMPLE_STEP));
  for (int i = 1; i < samples; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(samples);
    if (!world->is_walkable(zone, x1 + (x2 - x1) * t, y1 + (y2 - y1) * t)) {
      return false;
    }
  }
  return true;
}

// Los enemigos muertos a la espera de revivir no ocupan su celda.
bool Game::enemy_at_unlocked(ZoneId zone, float x, float y,
                             const Enemy *ignored) const {
  return std::any_of(
      enemies.begin(), enemies.end(), [&](const std::unique_ptr<Enemy> &enemy) {
        return enemy.get() != ignored && enemy->get_zone() == zone &&
               enemy->is_visible() && !enemy->is_dead() &&
               static_cast<int>(std::floor(enemy->get_x())) ==
                   static_cast<int>(std::floor(x)) &&
               static_cast<int>(std::floor(enemy->get_y())) ==
                   static_cast<int>(std::floor(y));
      });
}

bool Game::player_at_unlocked(ZoneId zone, float x, float y) const {
  return std::any_of(
      connected_clients.begin(), connected_clients.end(),
      [&](const auto &client) {
        const Player &player = players.at(client.second);
        return player.zone == zone &&
               static_cast<int>(std::floor(player.x)) ==
                   static_cast<int>(std::floor(x)) &&
               static_cast<int>(std::floor(player.y)) ==
                   static_cast<int>(std::floor(y));
      });
}

bool Game::remove_dead_enemies_unlocked() {
  const size_t before = enemies.size();
  enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                               [](const std::unique_ptr<Enemy> &e) {
                                 return e->should_be_removed();
                               }),
                enemies.end());
  return enemies.size() != before;
}

class Game::EnemyView : public EnemyWorld {
public:
  EnemyView(Game &g, const Enemy &e) : game(g), self(e) {}

  bool can_walk(ZoneId requested_zone, float x, float y) override {
    if (!game.world->is_walkable(requested_zone, x, y)) {
      return false;
    }
    const ObjectPos pos{requested_zone, static_cast<int>(std::floor(x)),
                        static_cast<int>(std::floor(y))};
    if (game.is_live_ore_unlocked(pos)) {
      return false;
    }
    // Moverse dentro de la propia celda siempre es valido.
    if (pos.x == static_cast<int>(std::floor(self.get_x())) &&
        pos.y == static_cast<int>(std::floor(self.get_y()))) {
      return true;
    }
    return !game.enemy_at_unlocked(requested_zone, x, y, &self) &&
           !game.player_at_unlocked(requested_zone, x, y);
  }

  bool visible_player(ZoneId requested_zone, float x, float y,
                      float max_distance, Target &target) override {
    return game.visible_player_unlocked(requested_zone, x, y, max_distance,
                                        target);
  }

  bool enemy_at(ZoneId requested_zone, float x, float y) override {
    return game.enemy_at_unlocked(requested_zone, x, y, &self);
  }

  bool damage_player(const std::string &player_name, int damage) override {
    return game.damage_player_unlocked(player_name, damage);
  }

  void spawn_projectile(const ProjectileSpec &projectile) override {
    game.projectiles.push_back(std::make_unique<Projectile>(projectile));
  }

private:
  Game &game;
  const Enemy &self;
};

bool Game::damage_player(const std::string &player_name, int amount) {
  std::lock_guard<std::mutex> lock(mtx);
  return damage_player_unlocked(player_name, amount);
}

bool Game::update(float dt) {
  std::lock_guard<std::mutex> lock(mtx);

    updating_world = true;
    const bool changed = update_world_unlocked(dt);
    updating_world = false;

    if (world_cleanup_pending) {
        clear_world_unlocked();
    }
    return changed;
}

bool Game::update_world_unlocked(float dt) {
    if (connected_clients.empty() || clock.is_finished()) {
        return false;
    }

  check_day_end_unlocked();

  if (clock.is_finished()) {
    return false;
  }

  clock.update(dt);
  check_day_end_unlocked();

  // para que si el dia termino se se actualicen los enemigos
  if (clock.is_finished()) {
    return false;
  }

  for (auto &entry : players) {
    entry.second.attack_cooldown_left =
        std::max(0.0f, entry.second.attack_cooldown_left - dt);
  }

  for (auto &trap : traps) {
    trap.update(dt);
  }
  apply_trap_damage_unlocked();

  bool changed = false;
  for (auto &enemy : enemies) {
    EnemyView view(*this, *enemy);
    if (enemy->act(view, dt)) {
      changed = true;
    }
  }

  for (auto &[id, animal] : animals) {
    auto next = animal->next_position(dt, rng);

    if (next &&
        can_place_object_unlocked({ZoneId::FARM_ZONE, next->x, next->y})) {

      animal->move_to(*next);
      changed = true;
    }
  }

    std::vector<std::pair<std::string, int>> projectile_hits;
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
        [&](const std::unique_ptr<Projectile>& projectile) {
            changed = true;
            if (!projectile->update(dt)) {
              return true;
            }
            const auto &spec = projectile->get_spec();
            if (!world->is_walkable(spec.zone, projectile->get_x(),
                                    projectile->get_y())) {
              return true;
            }
            for (const auto& [name, player] : players) {
                if (is_connected_unlocked(name) &&
                    player.zone == spec.zone && !player.unconscious &&
                    std::max(std::abs(player.x - projectile->get_x()),
                             std::abs(player.y - projectile->get_y())) < 0.5f) {
                    projectile_hits.emplace_back(name, spec.damage);
                    return true;
                }
            }
            return false;
        }), projectiles.end());
    for (const auto& [name, damage] : projectile_hits) {
        damage_player_unlocked(name, damage);
    }
    if (remove_dead_enemies_unlocked()) {
        changed = true;
    }
    return changed;
}

void Game::create_traps() {
  const TrapTimings spikes{static_cast<float>(config.spike_period),
                           static_cast<float>(config.spike_active_time),
                           config.spike_damage, 0};
  const TrapTimings flame{static_cast<float>(config.flame_period),
                          static_cast<float>(config.flame_active_time),
                          config.flame_damage, config.flame_max_length};

  for (const auto &[id, zone] : world->zones_data()) {
    if (id.kind != ZoneId::Kind::CAVE_LEVEL || zone == nullptr) {
      continue;
    }
    for (const StaticElement &element : zone->get_static_elements()) {
      const int x = element.cell.first;
      const int y = element.cell.second;
      TrapKind kind;
      FlameDirection direction = FlameDirection::UP;
      const TrapTimings *timings = nullptr;

      switch (element.type) {
      case StaticElementType::TRAP_SPIKES:
        kind = TrapKind::SPIKES;
        timings = &spikes;
        break;
      case StaticElementType::TRAP_FLAME_UP:
        kind = TrapKind::FLAME;
        direction = FlameDirection::UP;
        timings = &flame;
        break;
      case StaticElementType::TRAP_FLAME_DOWN:
        kind = TrapKind::FLAME;
        direction = FlameDirection::DOWN;
        timings = &flame;
        break;
      case StaticElementType::TRAP_FLAME_LEFT:
        kind = TrapKind::FLAME;
        direction = FlameDirection::LEFT;
        timings = &flame;
        break;
      case StaticElementType::TRAP_FLAME_RIGHT:
        kind = TrapKind::FLAME;
        direction = FlameDirection::RIGHT;
        timings = &flame;
        break;
      default:
        continue;
      }

      // random phase so the traps do not all activate at the same time
      const float phase = rng.next01() * timings->period;
      traps.emplace_back(id, kind, x, y, direction, *timings, phase, *world);
    }
  }
}

void Game::apply_trap_damage_unlocked() {
    bool any_damage = false;
    for (auto& trap : traps) {
        if (!trap.is_active()) {
            continue;
        }
        for (auto& [name, player] : players) {
            if (!is_connected_unlocked(name) ||
                player.zone != trap.get_zone() || player.unconscious) {
                continue;
            }
            const int cell_x = static_cast<int>(std::floor(player.x));
            const int cell_y = static_cast<int>(std::floor(player.y));
            if (!trap.covers(cell_x, cell_y)) {
                continue;
            }
            if (!trap.register_hit(name)) {
                continue;
            }
            // we do not use damage_player_unlocked: it counts the damage as
            // coming from an enemy, which would break the fight set
            if (apply_health(player, player.health - trap.get_damage(),
                             config.initial_health)) {
                any_damage = true;
            }
        }
    }
    if (any_damage) {
        check_day_end_unlocked();
    }
}

bool Game::attack_unlocked(int client_id) {
  if (clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);
  if (client_it == connected_clients.end()) {
    return false;
  }

  auto player_it = players.find(client_it->second);
  if (player_it == players.end()) {
    return false;
  }

  Player &player = player_it->second;

  if (player.unconscious || player.attack_cooldown_left > 0.0f) {
    return false;
  }

  player.attack_cooldown_left = PLAYER_ATTACK_COOLDOWN;

  const int damage = is_weakened(player.health, max_health)
                         ? config.sword_damage / 2
                         : config.sword_damage;

  for (auto &enemy : enemies) {
    if (!enemy->is_visible() || enemy->is_dead() ||
        enemy->get_zone() != player.zone || enemy->kind() == EnemyKind::SKULL) {
      continue;
    }

    const float distance = std::max(std::abs(enemy->get_x() - player.x),
                                    std::abs(enemy->get_y() - player.y));

    if (distance <= PLAYER_ATTACK_RANGE) {
      enemy->take_damage(damage);

      if (enemy->is_dead()) {
        handle_enemy_killed_unlocked(*enemy, client_it->second);
      }

      break;
    }
  }

  remove_dead_enemies_unlocked();

  player.energy = std::max(0, player.energy - ATTACK_ENERGY_COST);

  if (player.energy == 0) {
    player.unconscious = true;
  }

  check_day_end_unlocked();

  return true;
}

InteractionResult Game::mine_ore_unlocked(int client_id, int x, int y) {
    const auto client_it = connected_clients.find(client_id);
    if (client_it == connected_clients.end()) {
        return {};
    }

    const auto player_it = players.find(client_it->second);
    if (player_it == players.end()) {
        return {};
    }
    Player& player = player_it->second;

    if (clock.is_finished() || player.unconscious ||
        player.zone.kind != ZoneId::Kind::CAVE_LEVEL) {
        return {};
    }

    int target_x = static_cast<int>(std::floor(player.x));
    int target_y = static_cast<int>(std::floor(player.y));
    switch (player.facing) {
        case Direction::UP:    --target_y; break;
        case Direction::DOWN:  ++target_y; break;
        case Direction::LEFT:  --target_x; break;
        case Direction::RIGHT: ++target_x; break;
        case Direction::DEFAULT: return {};
    }
    if (target_x != x || target_y != y) {
        return {};
    }

    const ObjectPos pos{player.zone, x, y};
    if (!is_live_ore_unlocked(pos)) {
        return {};
    }

    const auto item = MiningRules::item_for_element(ore_index.at(pos));
    if (!item) {
        throw std::logic_error("Tipo de mineral invalido");
    }

    const int energy_cost = mining.energy_per_hit();
    if (player.energy < energy_cost) {
        return {false, std::nullopt, "Energia insuficiente"};
    }

    const Item mined_item(*item, Quality::BASE);
    if (!player.inventory.can_add_item(mined_item, 1)) {
        return {false, std::nullopt, "Inventario lleno"};
    }

    player.energy = std::max(0, player.energy - energy_cost);
    const int hits = ++ore_hits[pos];
    if (hits < mining.hits_required(*item)) {
        if (player.energy == 0) {
            player.unconscious = true;
            check_day_end_unlocked();
        }
        return {true};
    }

    depleted_ores.insert(pos);
    ore_hits.erase(pos);

    std::string message;
    if (*item == ItemType::LAPIS_LAZULI &&
        mining.roll_lapis_break(rng)) {
        message = "La piedra de lapislazuli se rompio";
    } else {
        player.inventory.add_item(mined_item, 1);
        message = "Obtuviste " + item_catalog.get_item_name(*item);
        if (*item == ItemType::SILVER && mining.roll_silver_herd(rng)) {
            spawn_orc_herd_unlocked(pos);
            message = "Obtuviste plata. Se avecina una manada de orcos!";
        }
    }

    if (player.energy == 0) {
        player.unconscious = true;
    }
    check_day_end_unlocked();
    return {true, std::nullopt, nullptr, message};
}

void Game::add_enemy(std::unique_ptr<Enemy> enemy) {
  std::lock_guard<std::mutex> lock(mtx);
  enemies.push_back(std::move(enemy));
}

void Game::handle_enemy_killed_unlocked(Enemy &enemy,
                                        const std::string &killer) {
  auto player = players.find(killer);
  if (player != players.end()) {
    for (const auto &[item, quantity] : drop_table.roll(enemy, rng)) {
      player->second.inventory.add_item(item, quantity);
    }
  }
  const int level = enemy.get_zone().kind == ZoneId::Kind::CAVE_LEVEL
                        ? enemy.get_zone().level
                        : 0;
  community_center.on_enemy_killed(enemy, level);
  reward_fight_unlocked();
  if (enemy.kind() != EnemyKind::VAMPIRE)
    return;
  for (auto &other : enemies) {
    if (other.get() != &enemy && other->kind() == EnemyKind::VAMPIRE &&
        other->get_group_id() == enemy.get_group_id()) {
      other->on_partner_died();
    }
  }
  if (player_incident_near_unlocked(enemy.get_zone(), enemy.get_x(),
                                    enemy.get_y(),
                                    enemy_config.blood_incident_radius)) {
    enemy.start_revive(enemy_config.blood_revive_seconds);
  }
}

bool Game::player_incident_near_unlocked(ZoneId zone, float x, float y,
                                          float radius) const {
    for (const auto& [client_id, name] : connected_clients) {
        const Player& player = players.at(name);
        if (player.zone == zone &&
            std::max(std::abs(player.x - x), std::abs(player.y - y)) <= radius &&
            (player.unconscious || is_weakened(player.health, max_health))) {
            return true;
        }
    }
    return false;
}

std::vector<EnemyState> Game::enemy_snapshot(ZoneId zone) const {

  std::vector<EnemyState> state;
  state.reserve(enemies.size());
  for (const auto &enemy : enemies) {
    if (enemy->get_zone() != zone || !enemy->is_visible()) {
      continue;
    }
    EnemyVariant variant = EnemyVariant::NONE;
    if (enemy->kind() == EnemyKind::VAMPIRE) {
      const auto *vampire = dynamic_cast<const Vampire *>(enemy.get());
      variant = vampire->is_female() ? EnemyVariant::FEMALE_VAMPIRE
                                     : EnemyVariant::MALE_VAMPIRE;
    }
    state.push_back(EnemyState{
        enemy->kind(), enemy->get_x(), enemy->get_y(), enemy->get_health(),
        enemy->get_max_health(), variant,
        dynamic_cast<const Vampire *>(enemy.get()) != nullptr &&
            dynamic_cast<const Vampire *>(enemy.get())->has_frenzy()});
  }
  return state;
}

std::vector<ProjectileState> Game::projectile_snapshot(ZoneId zone) const {
  std::vector<ProjectileState> state;
  for (const auto &projectile : projectiles) {
    const auto &spec = projectile->get_spec();
    if (spec.zone == zone) {
      state.push_back(
          {spec.green ? EnemyVariant::GREEN_FLAME : EnemyVariant::BLUE_FLAME,
           projectile->get_x(), projectile->get_y()});
    }
  }
  return state;
}

InventoryState Game::inventory_state(int client_id) const {

  const std::string &player_name = connected_clients.at(client_id);
  const Player &player = players.at(player_name);

  InventoryState state;
  state.coins = static_cast<uint32_t>(player.coins);
  state.selected_slot = static_cast<uint8_t>(player.selected_slot);

  const auto &stacks = player.inventory.get_stacks();

  for (size_t i = 0; i < stacks.size(); i++) {
    if (!stacks[i]) {
      continue;
    }

    const Stack &stack = *stacks[i];

    InventorySlotState slot;
    slot.index = static_cast<uint8_t>(i);
    slot.quality = stack.get_item().get_quality();
    slot.type = stack.get_item().get_type();
    slot.quantity = static_cast<uint8_t>(stack.get_quantity());

    state.slot_vector.push_back(slot);
  }
  return state;
}

TimeState Game::time_state() const {

  TimeState state;
  state.day = static_cast<uint16_t>(clock.get_day());
  state.hour = static_cast<uint8_t>(clock.get_hour());
  state.minute = static_cast<uint8_t>(clock.get_minute());
  state.finished = clock.is_finished();
  return state;
}

ServerMessage Game::game_state(int client_id) const {
  std::lock_guard<std::mutex> lock(mtx);

  const std::string &name = connected_clients.at(client_id);
  const Player &me = players.at(name);

  ServerMessage msg{};
  msg.type = MessageType::GAME_STATE;

  msg.zone = me.zone;

  msg.self_player = PlayerState{
      name,      me.x,       me.y,           me.health,     max_health,
      me.energy, max_energy, me.unconscious, me.appearance, me.facing};

    msg.players = snapshot(me.zone, name);
    msg.map_players = map_snapshot();
    
    msg.enemies = enemy_snapshot(me.zone);
    msg.projectiles = projectile_snapshot(me.zone);
    msg.inventory = inventory_state(client_id);
    msg.time = time_state();
    if (me.zone == ZoneId::FARM_ZONE) {
        msg.farm_plots = farm_plots_state();
        msg.animals = animal_snapshot();
    }
    msg.placed_objects = placed_objects_state(me.zone);
    msg.open_chest = chest_state(client_id, me);
    const auto bundle = get_open_bundle_unlocked(client_id, me);
    if (bundle) {
        msg.open_bundle = community_center.bundle_state(*bundle);
    }
    msg.game_completed = community_center.completed();
    msg.multiplayer_enabled = multiplayer_enabled;

    if (me.pending_gift) {
        const Gift& gift = *me.pending_gift;
        const Item item = gift.stack.get_item();

        msg.pending_gift = GiftState{
            gift.id,
            gift.sender,
            item.get_type(),
            item.get_quality(),
            1
        };
    }

  return msg;
}

bool Game::confirm_next_day(int client_id) {
  std::lock_guard<std::mutex> lock(mtx);

  if (!clock.is_finished()) {
    return false;
  }

  if (connected_clients.find(client_id) == connected_clients.end()) {
    return false;
  }

  if (ready_clients.find(client_id) != ready_clients.end()) {
    return false;
  }
  ready_clients.insert(client_id);
  return true;
}

bool Game::all_players_ready_no_mutex() const {
  if (!clock.is_finished() || connected_clients.empty()) {
    return false;
  }

  return ready_clients.size() == connected_clients.size();
}

bool Game::all_players_ready() const {
  std::lock_guard<std::mutex> lock(mtx);
  return all_players_ready_no_mutex();
}

bool Game::start_next_day_game() {
  std::lock_guard<std::mutex> lock(mtx);

  if (!all_players_ready_no_mutex()) {
    return false;
  }
  open_bundles.clear();

  for (auto &[name, player] : players) {
    const bool slept_well =
        !player.unconscious && is_at_shared_bed_unlocked(player);

    player.x = shared_bed_position.first;
    player.y = shared_bed_position.second;
    player.zone = ZoneId::HOUSE_ZONE;

    player.health = slept_well ? max_health : max_health / 2;

    player.energy = slept_well ? max_energy : max_energy / 2;

    player.unconscious = false;
    player.facing = Direction::DOWN;
    player.attack_cooldown_left = 0.0f;

    player.active_merchant.reset();
  }

  for (auto &entry : farm_plots) {
    entry.second.advance_day();
  }

  for (auto &[id, animal] : animals) {
    animal->advance_day();
  }

    clock.start_next_day();
    update_robin_catalog_unlocked();
    create_abandoned_chests();
    ready_clients.clear();

  return true;
}

std::optional<CharacterAppearance>
Game::appearance_for(const std::string &player_name) const {

  std::lock_guard<std::mutex> lock(mtx);

  const auto it = players.find(player_name);

  if (it == players.end()) {
    return std::nullopt;
  }

  return it->second.appearance;
}

bool Game::player_name(int client_id, std::string &player_name) const {
  std::lock_guard<std::mutex> lock(mtx);

  auto found = connected_clients.find(client_id);
  if (found == connected_clients.end()) {
    return false;
  }
  player_name = found->second;
  return true;
}

bool Game::name_to_client_id(int &client_id,
                             const std::string &player_name) const {
  std::lock_guard<std::mutex> lock(mtx);

  for (const auto &[id, name] : connected_clients) {
    if (name == player_name) {
      client_id = id;
      return true;
    }
  }
  return false;
}

std::vector<ItemSaveData> Game::save_inventory(const Storage &storage) const {
  std::vector<ItemSaveData> items;

  const auto &stacks = storage.get_stacks();

  for (size_t i = 0; i < stacks.size(); ++i) {
    if (!stacks[i]) {
      continue;
    }

    const Stack &stack = *stacks[i];

    items.push_back({stack.get_item().get_type(),
                     stack.get_item().get_quality(), stack.get_quantity(),
                     static_cast<int>(i)});
  }

  return items;
}

void Game::restore_inventory(Storage &storage,
                             const std::vector<ItemSaveData> &items,
                             const char *error_message) {

  for (const auto &saved : items) {
    Item item(saved.type, saved.quality);

    if (!storage.place_item(saved.index, item, saved.quantity)) {
      throw std::runtime_error(error_message);
    }
  }
}

void Game::save_players(GameSaveData &data) const {
  for (const auto &[player_name, player] : players) {
    PlayerSaveData saved;

    saved.name = player_name;
    saved.appearance = player.appearance;
    saved.x = player.x;
    saved.y = player.y;
    saved.health = player.health;
    saved.energy = player.energy;
    saved.coins = player.coins;
    saved.zone = player.zone;
    saved.bed_index = 0;
    saved.selected_slot = player.selected_slot;

    saved.inventory = save_inventory(player.inventory);

    data.players.push_back(std::move(saved));
  }
}

void Game::save_farm_plots(GameSaveData &data) const {
  for (const auto &[pos, plot] : farm_plots) {
    FarmPlotSaveData saved{};

    saved.x = pos.x;
    saved.y = pos.y;

    const Crop *crop = plot.get_crop();

    if (crop) {
      saved.has_crop = true;
      saved.crop = crop->get_save_data();
    }

    data.farm_plots.push_back(saved);
  }
}

void Game::save_decorations(GameSaveData &data) const {
  for (const auto &[pos, type] : decorations) {
    data.decorations.push_back({pos.zone, pos.x, pos.y, type});
  }
}

void Game::save_chests(GameSaveData &data) const {
  for (const auto &[pos, chest] : chests) {
    ChestSaveData saved{};

    saved.zone = pos.zone;
    saved.x = pos.x;
    saved.y = pos.y;

    saved.inventory = save_inventory(chest.storage);

    data.chests.push_back(std::move(saved));
  }
}

void Game::save_animals(GameSaveData &data) const {
  for (const auto &[id, animal] : animals) {
    AnimalSaveData saved;

    CellPos pos = animal->get_position();
    CellPos spawn = animal->get_spawn_position();

    saved.id = id;
    saved.type = animal->get_type();

    saved.x = pos.x;
    saved.y = pos.y;

    saved.spawn_x = spawn.x;
    saved.spawn_y = spawn.y;

    saved.days_without_production = animal->get_days_without_production();

    saved.pending_products = animal->get_pending_products();

    data.animals.push_back(saved);
  }
}

void Game::restore_players(const GameSaveData &data) {
  for (const auto &saved : data.players) {
    float x = saved.x;
    float y = saved.y;
    ZoneId zone = saved.zone;

    if (!world->is_walkable(zone, x, y)) {
      x = shared_bed_position.first;
      y = shared_bed_position.second;
      zone = ZoneId::HOUSE_ZONE;
    }

    Player player(x, y, saved.health, saved.energy, saved.coins, zone,
                  saved.appearance);

    player.selected_slot = saved.selected_slot;

    restore_inventory(player.inventory, saved.inventory,
                      "Inventario guardado invalido");

    players.emplace(saved.name, std::move(player));
  }
}

void Game::restore_farm_plots(const GameSaveData &data) {
  for (const auto &saved : data.farm_plots) {
    FarmPlot plot;

    if (saved.has_crop) {
      plot.restore_crop(saved.crop);
    }

    farm_plots.emplace(CellPos{saved.x, saved.y}, plot);
  }
}

void Game::restore_decorations(const GameSaveData &data) {
  for (const auto &saved : data.decorations) {
    const ObjectPos pos{saved.zone, saved.x, saved.y};

    if (!is_decoration(saved.type) || !can_place_object_unlocked(pos)) {

      throw std::runtime_error("Decoracion guardada invalida");
    }

    decorations.emplace(pos, saved.type);
  }
}

void Game::restore_chests(const GameSaveData &data) {
  for (const auto &saved : data.chests) {
    const ObjectPos pos{saved.zone, saved.x, saved.y};

    if (!can_place_object_unlocked(pos)) {
      throw std::runtime_error("Posicion de cofre invalida");
    }

    Chest chest;

    restore_inventory(chest.storage, saved.inventory,
                      "Inventario de cofre invalido");

    chests.emplace(pos, std::move(chest));
  }
}

void Game::restore_animals(const GameSaveData &data) {
  for (const auto &saved : data.animals) {
    CellPos spawn{saved.spawn_x, saved.spawn_y};

    std::unique_ptr<Animal> animal;

    if (saved.type == AnimalType::COW) {
      animal = std::make_unique<Cow>(spawn, config.cow_production_days);

    } else if (saved.type == AnimalType::CHICKEN) {
      animal = std::make_unique<Chicken>(spawn, config.chicken_production_days);

    } else {
      throw std::runtime_error("Tipo de animal invalido");
    }

    animal->restore_state({saved.x, saved.y}, saved.days_without_production,
                          saved.pending_products);

    animals.emplace(saved.id, std::move(animal));

    if (saved.id >= next_animal_id) {
      next_animal_id = saved.id + 1;
    }
  }
}

GameSaveData Game::get_save_data(const std::string &game_code,
                                 const std::string &game_name,
                                 const std::string &owner_name,
                                 const std::string &world_name,
                                 bool multiplayer) const {

  std::lock_guard<std::mutex> lock(mtx);

  GameSaveData data;

  data.game_code = game_code;
  data.game_name = game_name;
  data.owner_name = owner_name;
  data.world_name = world_name;
  data.multiplayer = multiplayer;
  data.day = clock.get_day();
  data.community_center = community_center.get_save_data();
  data.market_bonus_day = market_bonus_day;

  save_players(data);
  save_farm_plots(data);
  save_decorations(data);
  save_chests(data);
  save_animals(data);

  return data;
}

void Game::restore_save_data(const GameSaveData &data) {
  std::lock_guard<std::mutex> lock(mtx);

  players.clear();
  connected_clients.clear();
  ready_clients.clear();
  farm_plots.clear();
  decorations.clear();
  chests.clear();
  animals.clear();
  open_bundles.clear();
  completed_bundle_events.clear();
  ore_hits.clear();
  depleted_ores.clear();

  next_animal_id = 0;

  clock = GameClock(data.day, config.day_duration_seconds);

  update_robin_catalog_unlocked();
  create_abandoned_chests();

  multiplayer_enabled = data.multiplayer;

  community_center.restore_save_data(data.community_center);

  market_bonus_day = data.market_bonus_day;

  max_health = config.initial_health;
  max_energy = config.initial_energy;

  if (data.community_center.fight_reward_given) {
    max_health += max_health / 4;
    max_energy += max_energy / 4;
  }

  restore_players(data);
  restore_farm_plots(data);
  restore_decorations(data);
  restore_chests(data);
  restore_animals(data);
}

bool Game::select_slot(int client_id, int slot_index) {
    std::lock_guard<std::mutex> lock(mtx);

    auto client_it = connected_clients.find(client_id);
    if (client_it == connected_clients.end()) {
        return false;
    }

    Player &player = players.at(client_it->second);
    const auto &slots = player.inventory.get_stacks();

  if (slot_index < 0 || static_cast<size_t>(slot_index) >= slots.size()) {
    return false;
  }
  if (player.selected_slot == slot_index) {
    return false;
  }

  player.selected_slot = slot_index;
  return true;
}

int Game::get_selected_slot(int client_id) const {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);
  if (client_it == connected_clients.end()) {
    return -1;
  }

  return players.at(client_it->second).selected_slot;
}

void Game::check_day_end_unlocked() {
    close_unavailable_chests_unlocked();
    close_unavailable_bundles_unlocked();
    close_unavailable_gifts_unlocked();
    if (clock.is_finished()) {
        request_world_cleanup_unlocked();
        return;
    }
    if (connected_clients.empty()) {
        return;
    }

  for (const auto &connected : connected_clients) {
    const std::string &name = connected.second;

    if (!players.at(name).unconscious) {
      return;
    }
  }

    clock.finish_day();
    close_unavailable_chests_unlocked();
    close_unavailable_bundles_unlocked();
    close_unavailable_gifts_unlocked();
    for (const auto& entry : players) {
        community_center.on_player_left_room(entry.first);
    }
    request_world_cleanup_unlocked();
}

void Game::request_world_cleanup_unlocked() {
    world_cleanup_pending = true;
    if (!updating_world) {
        clear_world_unlocked();
    }
}

void Game::clear_world_unlocked() {
    enemies.clear();
    projectiles.clear();
    ore_hits.clear();
    depleted_ores.clear();
    world_cleanup_pending = false;
}

bool Game::is_connected_unlocked(const std::string& name) const {
    for (const auto& [client_id, connected_name] : connected_clients) {
        if (connected_name == name) {
            return true;
        }
    }
    return false;
}

bool Game::is_at_shared_bed_unlocked(const Player &player) const {
  if (player.zone != ZoneId::HOUSE_ZONE) {
    return false;
  }

  return std::floor(player.x) == std::floor(shared_bed_position.first) &&
         std::floor(player.y) == std::floor(shared_bed_position.second);
}

bool Game::buy_item(int client_id, MerchantType merchant,
                    const std::string &product, int quantity) {
  std::lock_guard<std::mutex> lock(mtx);

  auto itemt = item_catalog.get_item_type(product);
  if (!itemt) {
    return false;
  }
  ItemType type = *itemt;

  if (quantity <= 0 || clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  auto player_it = players.find(client_it->second);

  if (player_it == players.end()) {
    return false;
  }

  Player &player = player_it->second;

  if (player.active_merchant != merchant ||
      !near_merchant_unlocked(player, merchant)) {
    return false;
  }

  if (player.unconscious) {
    return false;
  }

  auto merchant_it = merchants.find(merchant);

  if (merchant_it == merchants.end()) {
    return false;
  }

  auto price = merchant_it->second->get_buy_price(type);

  if (!price) {
    return false;
  }

  const int total = market_buy_price_unlocked(*price) * quantity;

  if (total > player.coins) {
    return false;
  }

  Item item(type, Quality::BASE);

  if (!player.inventory.can_add_item(item, quantity)) {
    return false;
  }

  player.inventory.add_item(item, quantity);
  player.coins -= total;

  return true;
}

bool Game::sell_item(int client_id, MerchantType merchant,
                     const std::string &product, int quantity) {
  std::lock_guard<std::mutex> lock(mtx);

  auto itemt = item_catalog.get_item_type(product);
  if (!itemt) {
    return false;
  }
  ItemType type = *itemt;

  if (quantity <= 0 || clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  auto player_it = players.find(client_it->second);

  if (player_it == players.end()) {
    return false;
  }

  Player &player = player_it->second;

  if (player.active_merchant != merchant ||
      !near_merchant_unlocked(player, merchant)) {
    return false;
  }

  auto merchant_it = merchants.find(merchant);

  if (merchant_it == merchants.end()) {
    return false;
  }

  if (player.unconscious || !merchant_it->second->buys(type)) {
    return false;
  }

  std::map<Quality, int> quantities_to_sell;
  int remaining = quantity;

  for (const auto &slot : player.inventory.get_stacks()) {
    if (!slot || slot->get_item().get_type() != type) {
      continue;
    }

    int quantity_to_sell = std::min(remaining, slot->get_quantity());
    Quality quality = slot->get_item().get_quality();

    quantities_to_sell[quality] += quantity_to_sell;
    remaining -= quantity_to_sell;

    if (remaining == 0) {
      break;
    }
  }

  if (remaining != 0) {
    return false;
  }

  int total = 0;

  for (const auto &[quality, amount] : quantities_to_sell) {
    auto price = merchant_it->second->get_sell_price(type, quality);

    if (!price) {
      return false;
    }

    total += market_sell_price_unlocked(*price) * amount;
  }

  for (const auto &[quality, amount] : quantities_to_sell) {
    Item item(type, quality);

    if (!player.inventory.remove_quantity(item, amount)) {
      throw std::logic_error("Error al retirar los objetos vendidos");
    }
  }

  player.coins += total;

  return true;
}

bool Game::near_merchant_unlocked(const Player &player,
                                  MerchantType merchant) const {

  if (player.zone != ZoneId::VILLAGE_ZONE) {
    return false;
  }

  // tengo un puntero a zone, pero quiero uno a la clase hija village, se que
  // existe entonces hago un cast y convertimos de tipo zone a tipo village con
  // static_pointer_cast
  auto village = std::static_pointer_cast<const VillageZone>(
      world->zone(ZoneId::VILLAGE_ZONE));

  for (const auto &position : village->merchants()) {
    if (position.type == merchant) {
      constexpr float MAX_DISTANCE = 6.0f;
      // nos devuelve la distancia entre el jugador y el comerciante
      float distance = std::hypot(player.x - position.x, player.y - position.y);

      return distance <= MAX_DISTANCE;
    }
  }

  return false;
}

void Game::update_robin_catalog_unlocked() {
  merchants.at(MerchantType::ROBIN) =
      std::make_unique<Robin>(item_catalog, clock.get_day());
}

bool Game::interact_with_merchant_unlocked(int client_id,
                                           MerchantType merchant) {

  if (clock.is_finished() || merchants.find(merchant) == merchants.end()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  auto player_it = players.find(client_it->second);

  if (player_it == players.end()) {
    return false;
  }

  Player &player = player_it->second;

  if (player.unconscious || !near_merchant_unlocked(player, merchant)
      || player.energy < config.merchant_energy_cost) {
       return false;
  }

  player.active_merchant = merchant;

    player.energy -= config.merchant_energy_cost;

    if (player.energy == 0) {
        player.unconscious = true;
        check_day_end_unlocked();
    }

    return true;
}

// Busca si hay otro jugador conectado en la misma zona y en la
// celda cliqueada. Excluye al jugador que realiza la interaccion.
// Devuelve el nombre del jugador encontrado o nullopt si no hay ninguno.
std::optional<std::string> Game::player_interact_unlocked(int client_id, 
                            const Player& player, int x, int y) const {

    for (const auto& [id, name] : connected_clients) {

        if (id != client_id) {
            const Player& other = players.at(name);

            if (other.zone == player.zone &&
                static_cast<int>(other.x) == x &&
                static_cast<int>(other.y) == y) {

                return name;
            }
        }
    }

    return std::nullopt;
}

std::optional<MerchantType> Game::get_active_merchant(int client_id) const {
  std::lock_guard<std::mutex> lock(mtx);

  if (clock.is_finished()) {
    return std::nullopt;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return std::nullopt;
  }

  auto player_it = players.find(client_it->second);

  if (player_it == players.end()) {
    return std::nullopt;
  }

  const Player &player = player_it->second;

  if (player.unconscious || !player.active_merchant) {
    return std::nullopt;
  }

  if (!near_merchant_unlocked(player, *player.active_merchant)) {
    return std::nullopt;
  }

  return player.active_merchant;
}

std::optional<std::string> Game::get_merchant_catalog(int client_id) const {
  std::lock_guard<std::mutex> lock(mtx);

  if (clock.is_finished()) {
    return std::nullopt;
  }

  auto client_it = connected_clients.find(client_id);
  if (client_it == connected_clients.end()) {
    return std::nullopt;
  }

  auto player_it = players.find(client_it->second);
  if (player_it == players.end()) {
    return std::nullopt;
  }

  const Player &player = player_it->second;

  if (player.unconscious || !player.active_merchant ||
      !near_merchant_unlocked(player, *player.active_merchant)) {
    return std::nullopt;
  }

  auto merchant_it = merchants.find(*player.active_merchant);
  if (merchant_it == merchants.end()) {
    return std::nullopt;
  }

  const Merchant &merchant = *merchant_it->second;

  std::ostringstream catalog;

  catalog << "Items for sale:\n";

  bool has_sales = false;

  for (ItemType type : merchant.get_items_for_sale()) {
    auto price = merchant.get_buy_price(type);

    if (price) {
      catalog << item_catalog.get_item_name(type) << ": "
              << market_buy_price_unlocked(*price) << " coins\n";
      has_sales = true;
    }
  }

  if (!has_sales) {
    catalog << "None\n";
  }

  catalog << "Items accepted for sale (base quality prices):\n";

  bool has_purchases = false;

  for (ItemType type : merchant.get_items_to_buy()) {
    auto price = merchant.get_sell_price(type, Quality::BASE);

    if (price) {
      catalog << item_catalog.get_item_name(type) << ": "
              << market_sell_price_unlocked(*price) << " coins\n";
      has_purchases = true;
    }
  }

  if (!has_purchases) {
    catalog << "None\n";
  }

  return catalog.str();
}

bool Game::till_soil_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  if (player.zone != ZoneId::FARM_ZONE || player.unconscious ||
      player.energy < config.till_energy_cost) {
    return false;
  }

  const auto &slots = player.inventory.get_stacks();
  const auto &selected = slots[player.selected_slot];
  // chequeo que tenga seleccionada la pala
  if (!selected || selected->get_item().get_type() != ItemType::SHOVEL) {
    return false;
  }

  if (x < 0 || y < 0 || x >= farm->width() || y >= farm->height()) {
    return false;
  }

  const int player_x = static_cast<int>(std::floor(player.x));
  const int player_y = static_cast<int>(std::floor(player.y));

  if (std::abs(player_x - x) > 1 || std::abs(player_y - y) > 1) {
    return false;
  }

  if (!farm->is_farmland(x, y) ||
        farm->cabin().contains_cell(x, y) ||
        farm->portal_at(x + 0.5f, y + 0.5f).has_value()) {
        return false;
  }

  CellPos pos{x, y};

  if (has_animal_at_unlocked(pos) ||
      has_placed_object_unlocked({ZoneId::FARM_ZONE, x, y})) {
    return false;
  }

  bool inserted = farm_plots.emplace(pos, FarmPlot{}).second;

  if (!inserted) {
    return false;
  }

  player.energy = std::max(0, player.energy - config.till_energy_cost);

  if (player.energy == 0) {
    player.unconscious = true;
    check_day_end_unlocked();
  }

  return true;
}

std::optional<ItemType> Game::crop_type_for_seed(ItemType seed_type) {
  if (seed_type == ItemType::STRAWBERRY_SEED) {
    return ItemType::STRAWBERRY;
  }

  if (seed_type == ItemType::ONION_SEED) {
    return ItemType::ONION;
  }

  if (seed_type == ItemType::POTATO_SEED) {
    return ItemType::POTATO;
  }

  if (seed_type == ItemType::PUMPKIN_SEED) {
    return ItemType::PUMPKIN;
  }

  return std::nullopt;
}

Quality Game::quality_from_score(int score, const GameConfig &config) {
  if (score >= config.quality_perfect_threshold) {
    return Quality::PERFECT;
  }
  if (score >= config.quality_incredible_threshold) {
    return Quality::INCREDIBLE;
  }
  if (score >= config.quality_excellent_threshold) {
    return Quality::EXCELLENT;
  }
  if (score >= config.quality_good_threshold) {
    return Quality::GOOD;
  }
  return Quality::BASE;
}

int Game::generate_luck(int minimum, int maximum) {
  static thread_local std::mt19937 generator(std::random_device{}());
  std::uniform_int_distribution<int> distribution(minimum, maximum);
  return distribution(generator);
}

bool Game::plant_seed_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  const auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  if (player.zone != ZoneId::FARM_ZONE || player.unconscious ||
      player.energy < config.plant_energy_cost) {
    return false;
  }

  if (x < 0 || y < 0 || x >= farm->width() || y >= farm->height()) {
    return false;
  }

  const int player_x = static_cast<int>(player.x);
  const int player_y = static_cast<int>(player.y);

  if (std::abs(player_x - x) > 1 || std::abs(player_y - y) > 1) {
    return false;
  }

  auto plot_it = farm_plots.find(CellPos{x, y});
  if (plot_it == farm_plots.end() || plot_it->second.has_crop()) {
    return false;
  }

  const auto &slots = player.inventory.get_stacks();
  const auto &selected = slots[player.selected_slot];
  if (!selected) {
    return false;
  }

  const auto crop_type = crop_type_for_seed(selected->get_item().get_type());
  if (!crop_type) {
    return false;
  }

  const int waterings = config.crop_waterings.at(*crop_type);
  const int growth_days = config.crop_growth_days.at(*crop_type);
  const int regrowth_days = config.crop_regrowth_days.at(*crop_type);
  const int tolerated_missed =
      config.crop_missed_water_tolerance.at(*crop_type);
  const auto removed =
      player.inventory.remove_item(player.selected_slot, RemoveMode::ONE);

  if (!removed) {
    return false;
  }

  if (!plot_it->second.plant(*crop_type, waterings, growth_days, regrowth_days,
                             tolerated_missed)) {
    player.inventory.add_item(removed->get_item(), removed->get_quantity());
    return false;
  }

  player.energy -= config.plant_energy_cost;

  if (player.energy == 0) {
    player.unconscious = true;
    check_day_end_unlocked();
  }

  return true;
}

bool Game::water_crop_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  const auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  if (player.zone != ZoneId::FARM_ZONE || player.unconscious ||
      player.energy < config.water_energy_cost) {
    return false;
  }

  if (x < 0 || y < 0 || x >= farm->width() || y >= farm->height()) {
    return false;
  }

  const int player_x = static_cast<int>(player.x);
  const int player_y = static_cast<int>(player.y);

  if (std::abs(player_x - x) > 1 || std::abs(player_y - y) > 1) {
    return false;
  }

  const auto &slots = player.inventory.get_stacks();

  if (player.selected_slot < 0 ||
      static_cast<size_t>(player.selected_slot) >= slots.size()) {
    return false;
  }

  const auto &selected = slots[static_cast<size_t>(player.selected_slot)];

  if (!selected || selected->get_item().get_type() != ItemType::WATERING_CAN) {
    return false;
  }

  auto plot_it = farm_plots.find(CellPos{x, y});

  if (plot_it == farm_plots.end()) {
    return false;
  }

  if (!plot_it->second.water(clock.elapsed_game_minutes())) {
    return false;
  }

  player.energy -= config.water_energy_cost;

  if (player.energy == 0) {
    player.unconscious = true;
    check_day_end_unlocked();
  }

  return true;
}

bool Game::harvest_crop_unlocked(int client_id, int x, int y) {
  if (clock.is_finished()) {
    return false;
  }

  const auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  if (player.zone != ZoneId::FARM_ZONE || player.unconscious ||
      player.energy < config.harvest_energy_cost) {
    return false;
  }

  if (x < 0 || y < 0 || x >= farm->width() || y >= farm->height()) {
    return false;
  }

  const int player_x = static_cast<int>(player.x);
  const int player_y = static_cast<int>(player.y);

  if (std::abs(player_x - x) > 1 || std::abs(player_y - y) > 1) {
    return false;
  }

  auto plot_it = farm_plots.find(CellPos{x, y});

  if (plot_it == farm_plots.end()) {
    return false;
  }

  const Crop *crop = plot_it->second.get_crop();

  if (!crop || !crop->is_ready_to_harvest()) {
    return false;
  }

  const int luck_percent =
      generate_luck(config.quality_luck_min_pct, config.quality_luck_max_pct);

  const int score =
      crop->quality_score(clock.elapsed_game_minutes(), luck_percent,
                          config.quality_watering_minutes_per_point,
                          config.quality_missed_watering_penalty,
                          config.quality_harvest_minutes_per_point);

  const Quality quality = quality_from_score(score, config);

  std::cout << "score=" << score << " quality=" << static_cast<int>(quality)
            << " luck=" << luck_percent << "\n";

  const Item item(crop->get_type(), quality);

  if (!player.inventory.can_add_item(item, 1)) {
    return false;
  }

  if (!plot_it->second.harvest()) {
    return false;
  }

  if (player.inventory.add_item(item, 1) != 0) {
    throw std::logic_error("No se pudo almacenar la cosecha");
  }

  player.energy -= config.harvest_energy_cost;

  if (player.energy == 0) {
    player.unconscious = true;
    check_day_end_unlocked();
  }

  return true;
}

std::vector<FarmPlotState> Game::farm_plots_state() const {
  std::vector<FarmPlotState> states;

  for (const auto &[pos, plot] : farm_plots) {
    FarmPlotState state{};

    state.cell_x = static_cast<uint16_t>(pos.x);
    state.cell_y = static_cast<uint16_t>(pos.y);

    const Crop *crop = plot.get_crop();

    if (crop) {
      state.has_crop = true;
      state.crop_type = crop->get_type();

      state.days_grown = static_cast<uint16_t>(crop->get_days_grown());

      state.growth_days = static_cast<uint16_t>(crop->get_growth_days());

      state.needs_water = crop->needs_water(clock.elapsed_game_minutes());

      state.ready_to_harvest = crop->is_ready_to_harvest();
    }

    states.push_back(state);
  }

  return states;
}

bool Game::is_decoration(ItemType type) {
    switch (type) {
        case ItemType::CHAIR:
        case ItemType::BARREL_CLOSED:
        case ItemType::BARREL_SWORDS:
        case ItemType::BARREL_WATER:
        case ItemType::CRATE_1:
        case ItemType::CRATE_2:
        case ItemType::FLOWERS_1:
        case ItemType::FLOWERS_2:
        case ItemType::ARMCHAIR:
        case ItemType::POTTED_PLANT:
        case ItemType::WELL:
        case ItemType::STATUE:
        case ItemType::BEAM:
            return true;

  default:
    return false;
  }
}

bool Game::has_placed_object_unlocked(const ObjectPos &pos) const {
  return decorations.find(pos) != decorations.end() ||
         chests.find(pos) != chests.end();
}

bool Game::is_live_ore_unlocked(const ObjectPos& pos) const {
    return ore_index.count(pos) > 0 && depleted_ores.count(pos) == 0;
}

void Game::reset_cave_ores_unlocked(int level) {
    const ZoneId zone{ZoneId::Kind::CAVE_LEVEL, level};
    for (auto it = ore_hits.begin(); it != ore_hits.end();) {
        if (it->first.zone == zone) {
            it = ore_hits.erase(it);
        } else {
            ++it;
        }
    }
    for (auto it = depleted_ores.begin(); it != depleted_ores.end();) {
        if (it->zone == zone) {
            it = depleted_ores.erase(it);
        } else {
            ++it;
        }
    }
}

// Celdas donde no puede aparecer un enemigo: minerales, cerca de un jugador
// o ya ocupadas por otro enemigo.
bool Game::spawn_blocked_unlocked(ZoneId zone, int x, int y) const {
    if (is_live_ore_unlocked({zone, x, y})) {
        return true;
    }

    for (const auto& client : connected_clients) {
        const auto player_it = players.find(client.second);
        if (player_it == players.end() ||
            player_it->second.zone != zone) {
            continue;
        }
        const Player& player = player_it->second;
        const int player_x = static_cast<int>(std::floor(player.x));
        const int player_y = static_cast<int>(std::floor(player.y));
        if (std::max(std::abs(x - player_x),
                     std::abs(y - player_y)) <= 1) {
            return true;
        }
    }

    for (const auto& enemy : enemies) {
        if (enemy->get_zone() == zone && !enemy->is_dead() &&
            static_cast<int>(std::floor(enemy->get_x())) == x &&
            static_cast<int>(std::floor(enemy->get_y())) == y) {
            return true;
        }
    }
    return false;
}

void Game::spawn_orc_herd_unlocked(const ObjectPos& stone) {
    const auto cave = std::dynamic_pointer_cast<const CaveLevel>(
        world->zone(stone.zone));
    if (!cave) {
        return;
    }

    const auto is_blocked = [this, zone = stone.zone](int x, int y) {
        return spawn_blocked_unlocked(zone, x, y);
    };

    const std::pair<float, float> anchor{
        static_cast<float>(stone.x) + 0.5f,
        static_cast<float>(stone.y) + 0.5f
    };
    auto spawned = spawner.spawn_orc_herd(
        stone.zone, *cave, anchor, is_blocked);
    for (auto& enemy : spawned) {
        enemies.push_back(std::move(enemy));
    }
}

bool Game::can_place_object_unlocked(const ObjectPos &pos) const {
  const auto &[zone, x, y] = pos;

  if (zone != ZoneId::FARM_ZONE && zone != ZoneId::HOUSE_ZONE) {
    return false;
  }

  const auto area = world->zone(zone);

  if (x < 0 || y < 0 || x >= area->width() || y >= area->height()) {
    return false;
  }

  const auto &grid = zone == ZoneId::FARM_ZONE ? farm->grid() : house->grid();

  const size_t index = static_cast<size_t>(y) * area->width() + x;

  const Tile tile = grid[index];

  if (tile != Tile::GRASS && tile != Tile::FLOOR) {
    return false;
  }

  if (has_placed_object_unlocked(pos) || area->portal_at(x + 0.5f, y + 0.5f)) {
    return false;
  }

  // Validaciones exclusivas de la granja
  if (zone == ZoneId::FARM_ZONE) {
    if (has_animal_at_unlocked({x, y}) ||
        farm_plots.find(CellPos{x, y}) != farm_plots.end() ||
        farm->cabin().contains_cell(x, y)) {
      return false;
    }
  }

  // No colocar sobre la cama de la casa
  if (zone == ZoneId::HOUSE_ZONE &&
      static_cast<int>(shared_bed_position.first) == x &&
      static_cast<int>(shared_bed_position.second) == y) {
    return false;
  }

  // No colocar sobre jugadores de la misma zona
  for (const auto &entry : players) {
    const Player &player = entry.second;

    if (player.zone == zone && static_cast<int>(player.x) == x &&
        static_cast<int>(player.y) == y) {
      return false;
    }
  }

  // No bloquear posiciones de llegada de portales
  for (const auto &entry : world->zones_data()) {
    for (const Portal &portal : entry.second->get_portals()) {
      if (portal.destination == zone &&
          static_cast<int>(portal.arrival.first) == x &&
          static_cast<int>(portal.arrival.second) == y) {
        return false;
      }
    }
  }

  return true;
}

bool Game::place_object_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  if (player.unconscious) {
    return false;
  }

  const ObjectPos pos{player.zone, x, y};

  if (!can_place_object_unlocked(pos)) {
    return false;
  }

  const int player_x = static_cast<int>(player.x);

  const int player_y = static_cast<int>(player.y);

  if (std::abs(player_x - x) > 5 || std::abs(player_y - y) > 5) {
    return false;
  }

  const auto &slots = player.inventory.get_stacks();
  const int slot = player.selected_slot;

  if (slot < 0 || static_cast<size_t>(slot) >= slots.size() || !slots[slot]) {
    return false;
  }

  const ItemType type = slots[slot]->get_item().get_type();

  if (type == ItemType::COW_SPAWN_EGG) {
    return place_animal_unlocked(player, slot, {x, y}, AnimalType::COW);
  }

  if (type == ItemType::CHICKEN_SPAWN_EGG) {
    return place_animal_unlocked(player, slot, {x, y}, AnimalType::CHICKEN);
  }

  if (type == ItemType::CHEST) {
    chests.try_emplace(pos);

  } else if (is_decoration(type)) {
    decorations.emplace(pos, type);

  } else {
    return false;
  }

  if (!player.inventory.remove_item(slot, RemoveMode::ONE)) {
    if (type == ItemType::CHEST) {
      chests.erase(pos);
    } else {
      decorations.erase(pos);
    }

    return false;
  }

  return true;
}

std::vector<PlacedObjectState> Game::placed_objects_state(ZoneId zone) const {
  std::vector<PlacedObjectState> result;

  result.reserve(decorations.size() + chests.size());

  for (const auto &[pos, type] : decorations) {
    if (pos.zone != zone) {
      continue;
    }

    result.push_back(
        {static_cast<uint16_t>(pos.x), static_cast<uint16_t>(pos.y), type});
  }

  for (const auto &entry : chests) {
    const ObjectPos &pos = entry.first;

    if (pos.zone != zone) {
      continue;
    }

    result.push_back({static_cast<uint16_t>(pos.x),
                      static_cast<uint16_t>(pos.y), ItemType::CHEST});
  }

  return result;
}

bool Game::near_object_unlocked(const Player &player,
                                const ObjectPos &pos) const {

  if (player.zone != pos.zone) {
    return false;
  }

  const int player_x = static_cast<int>(player.x);
  const int player_y = static_cast<int>(player.y);

  return std::abs(player_x - pos.x) <= 5 && std::abs(player_y - pos.y) <= 5;
}

bool Game::close_chest_unlocked(int client_id) {
  for (auto &[pos, chest] : chests) {
    if (chest.get_opened_by() == client_id) {
      return chest.close(client_id);
    }
  }

  return false;
}

bool Game::close_chest(int client_id) {
  std::lock_guard<std::mutex> lock(mtx);

  return close_chest_unlocked(client_id);
}

bool Game::open_chest_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  const ObjectPos pos{player.zone, x, y};

  if (player.unconscious || !near_object_unlocked(player, pos)) {
    return false;
  }

  auto chest_it = chests.find(pos);

  if (chest_it == chests.end()) {
    return false;
  }

  Chest &chest = chest_it->second;

  if (chest.is_opened()) {
    return false;
  }

  // antes de abrir un cofre si tenemos otro abierto lo cerramos
  close_chest_unlocked(client_id);

  return chest.open(client_id);
}

void Game::close_unavailable_chests_unlocked() {
  for (auto &[pos, chest] : chests) {
    if (!chest.is_opened()) {
      continue;
    }

    const int client_id = chest.get_opened_by();

    auto client_it = connected_clients.find(client_id);

    if (clock.is_finished() || client_it == connected_clients.end()) {

      chest.close(client_id);
      continue;
    }

    const Player &player = players.at(client_it->second);

    if (player.unconscious || !near_object_unlocked(player, pos)) {

      chest.close(client_id);
    }
  }
}

Chest *Game::get_open_chest_unlocked(int client_id, const Player &player) {

  if (clock.is_finished() || player.unconscious) {
    return nullptr;
  }

  for (auto &[pos, chest] : chests) {
    if (chest.get_opened_by() == client_id &&
        near_object_unlocked(player, pos)) {
      return &chest;
    }
  }

  return nullptr;
}

bool Game::deposit_item(int client_id, int slot_index, RemoveMode mode) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  Chest *chest = get_open_chest_unlocked(client_id, player);

  if (!chest) {
    return false;
  }

  return player.inventory.transfer_item(chest->storage, slot_index, mode);
}

bool Game::withdraw_item(int client_id, int slot_index, RemoveMode mode) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  Chest *chest = get_open_chest_unlocked(client_id, player);

  if (!chest) {
    return false;
  }

  return chest->storage.transfer_item(player.inventory, slot_index, mode);
}

// optional ya que nuestro open_chest espera optional
std::optional<ChestState> Game::chest_state(int client_id,
                                            const Player &player) const {

  if (clock.is_finished() || player.unconscious) {
    return std::nullopt;
  }

  for (const auto &[pos, chest] : chests) {
    if (chest.get_opened_by() != client_id ||
        !near_object_unlocked(player, pos)) {
      continue;
    }

    ChestState state{};

    state.cell_x = static_cast<uint16_t>(pos.x);
    state.cell_y = static_cast<uint16_t>(pos.y);

    const auto &stacks = chest.storage.get_stacks();

    for (size_t i = 0; i < stacks.size(); ++i) {
      if (!stacks[i]) {
        continue;
      }

      const Stack &stack = *stacks[i];

      state.slot_vector.push_back({static_cast<uint8_t>(i),
                                   stack.get_item().get_type(),
                                   stack.get_item().get_quality(),
                                   static_cast<uint8_t>(stack.get_quantity())});
    }

    return state;
  }

  return std::nullopt;
}

bool Game::has_animal_at_unlocked(CellPos pos) const {
  for (const auto &[id, animal] : animals) {
    const CellPos current = animal->get_position();

    if (current.x == pos.x && current.y == pos.y) {
      return true;
    }
  }

  return false;
}

int Game::count_animals_unlocked(AnimalType type) const {
  int count = 0;

  for (const auto &[id, animal] : animals) {
    if (animal->get_type() == type) {
      ++count;
    }
  }

  return count;
}

bool Game::place_animal_unlocked(Player &player, int slot, CellPos pos,
                                 AnimalType type) {

  // Los animales solo pueden colocarse en la granja
  if (player.zone != ZoneId::FARM_ZONE) {
    return false;
  }

  int limit;

  if (type == AnimalType::COW) {
    limit = config.max_cows;
  } else {
    limit = config.max_chickens;
  }

  // Verifico que no se haya alcanzado el limite de animales
  if (count_animals_unlocked(type) >= limit) {
    return false;
  }

  // Creo el animal correspondiente
  std::unique_ptr<Animal> animal;

  if (type == AnimalType::COW) {
    animal = std::make_unique<Cow>(pos, config.cow_production_days);
  } else {
    animal = std::make_unique<Chicken>(pos, config.chicken_production_days);
  }

  // Agrego el animal a la granja
  bool inserted = animals.emplace(next_animal_id, std::move(animal)).second;

  if (!inserted) {
    return false;
  }

  // Retiro el huevo generador del inventario
  if (!player.inventory.remove_item(slot, RemoveMode::ONE)) {
    animals.erase(next_animal_id);
    return false;
  }

  next_animal_id++;

  return true;
}

Animal *Game::get_near_animal_unlocked(const Player &player, int animal_id) {

  if (player.zone != ZoneId::FARM_ZONE || player.unconscious ||
      clock.is_finished()) {
    return nullptr;
  }

  auto animal_it = animals.find(animal_id);

  if (animal_it == animals.end()) {
    return nullptr;
  }

  CellPos pos = animal_it->second->get_position();

  int player_x = static_cast<int>(player.x);
  int player_y = static_cast<int>(player.y);

  if (std::abs(player_x - pos.x) > 1 || std::abs(player_y - pos.y) > 1) {
    return nullptr;
  }

  return animal_it->second.get();
}

bool Game::collect_animal_product_unlocked(int client_id, int animal_id) {

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  Animal *animal = get_near_animal_unlocked(player, animal_id);

  if (!animal || !animal->has_product()) {
    return false;
  }

  // Obtengo el costo de energia segun el animal
  int energy_cost;

  if (animal->get_type() == AnimalType::COW) {
    energy_cost = config.milk_energy_cost;
  } else {
    energy_cost = config.collect_egg_energy_cost;
  }

  if (player.energy < energy_cost) {
    return false;
  }

  Item product(animal->get_product(), Quality::BASE);

  // Verifico que haya lugar en el inventario
  if (!player.inventory.can_add_item(product, 1)) {
    return false;
  }

  if (!animal->collect()) {
    return false;
  }

  if (player.inventory.add_item(product, 1) != 0) {
    throw std::logic_error("No se pudo guardar el producto animal");
  }

  player.energy -= energy_cost;

  if (player.energy == 0) {
    player.unconscious = true;
    check_day_end_unlocked();
  }

  return true;
}

std::vector<AnimalState> Game::animal_snapshot() const {
  std::vector<AnimalState> states;

  for (const auto &[id, animal] : animals) {
    CellPos pos = animal->get_position();

    AnimalState state;

    state.id = id;
    state.type = animal->get_type();
    state.cell_x = static_cast<uint16_t>(pos.x);
    state.cell_y = static_cast<uint16_t>(pos.y);
    state.has_product = animal->has_product();

    states.push_back(state);
  }

  return states;
}

bool Game::donate_item(int client_id, int slot_index) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  const auto bundle = get_open_bundle_unlocked(client_id, player);

  if (!bundle) {
    return false;
  }

  const auto &slots = player.inventory.get_stacks();

  if (slot_index < 0 || static_cast<size_t>(slot_index) >= slots.size() ||
      !slots[slot_index]) {
    return false;
  }

  const Item item = slots[slot_index]->get_item();

  if (community_center.accepted_quantity(*bundle, item.get_type(),
                                         item.get_quality(), 1) == 0) {
    return false;
  }

  if (!player.inventory.remove_item(slot_index, RemoveMode::ONE)) {
    return false;
  }

  if (!community_center.donate_item(*bundle, item.get_type(),
                                    item.get_quality(), 1)) {
    throw std::logic_error("Error al registrar la donacion");
  }

  if (community_center.item_set_done(*bundle)) {
    reward_item_bundle_unlocked(*bundle);
    completed_bundle_events.push_back(*bundle);
  }

  return true;
}

// se fija para los elementos de la community_center_zone cual de ellos es
// el que cliqueo el user y devuelve que set es el que corresponde
std::optional<BundleType> Game::bundle_at_unlocked(int x, int y) const {

  auto zone = world->zone(ZoneId::COMMUNITY_CENTER_ZONE);

  if (!zone) {
    return std::nullopt;
  }

  for (const auto &element : zone->get_static_elements()) {
    if (element.cell.first != x || element.cell.second != y) {
      continue;
    }

    switch (element.type) {
    case StaticElementType::OFFERING_CROPS:
      return BundleType::CROPS;

    case StaticElementType::OFFERING_METALS:
      return BundleType::METALS;

    case StaticElementType::OFFERING_ANIMALS:
      return BundleType::ANIMALS;

    case StaticElementType::OFFERING_FIGHT:
      return BundleType::FIGHT;

    case StaticElementType::OFFERING_MONEY:
      return BundleType::MONEY;

    default:
      break;
    }
  }

  return std::nullopt;
}

bool Game::open_bundle_unlocked(int client_id, int x, int y) {

  if (clock.is_finished()) {
    return false;
  }

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end()) {
    return false;
  }

  const Player &player = players.at(client_it->second);

  const ObjectPos pos{ZoneId::COMMUNITY_CENTER_ZONE, x, y};

  if (player.unconscious || !near_object_unlocked(player, pos)) {
    return false;
  }

  if (!bundle_at_unlocked(x, y)) {
    return false;
  }

  open_bundles.insert_or_assign(client_id, pos);

  return true;
}

bool Game::close_bundle(int client_id) {
  std::lock_guard<std::mutex> lock(mtx);

  return open_bundles.erase(client_id) > 0;
}

std::optional<BundleType>
Game::get_open_bundle_unlocked(int client_id, const Player &player) const {

  auto it = open_bundles.find(client_id);

  if (clock.is_finished() || player.unconscious || it == open_bundles.end()) {
    return std::nullopt;
  }

  if (!near_object_unlocked(player, it->second)) {
    return std::nullopt;
  }

  return bundle_at_unlocked(it->second.x, it->second.y);
}

bool Game::donate_money(int client_id, int quantity) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end() || quantity <= 0) {
    return false;
  }

  Player &player = players.at(client_it->second);

  const auto bundle = get_open_bundle_unlocked(client_id, player);

  if (bundle != BundleType::MONEY) {
    return false;
  }

  const int accepted =
      std::min({quantity, player.coins, community_center.money_remaining()});

  if (!community_center.donate_money(accepted)) {
    return false;
  }

  player.coins -= accepted;

  if (community_center.money_set_done()) {
    market_bonus_day = clock.get_day() + 1;
    completed_bundle_events.push_back(BundleType::MONEY);
  }

  return true;
}

int Game::market_buy_price_unlocked(int price) const {
  if (clock.get_day() == market_bonus_day) {
    return price / 2 + price % 2;
  }

  return price;
}

int Game::market_sell_price_unlocked(int price) const {
  if (clock.get_day() == market_bonus_day) {
    return price * 2;
  }

  return price;
}

void Game::close_unavailable_bundles_unlocked() {
  auto it = open_bundles.begin();

  while (it != open_bundles.end()) {
    const int client_id = it->first;

    auto client_it = connected_clients.find(client_id);

    if (client_it == connected_clients.end()) {
      it = open_bundles.erase(it);
    } else {
      const Player &player = players.at(client_it->second);

      if (!get_open_bundle_unlocked(client_id, player)) {
        it = open_bundles.erase(it);
      } else {
        ++it;
      }
    }
  }
}

void Game::reward_item_bundle_unlocked(BundleType bundle) {
  for (auto &[name, player] : players) {
    switch (bundle) {
    case BundleType::METALS:
      player.coins += 500;
      break;

    case BundleType::CROPS:
      player.inventory.add_item(Item(ItemType::STRAWBERRY_SEED, Quality::BASE),
                                5);

      player.inventory.add_item(Item(ItemType::ONION_SEED, Quality::BASE), 5);

      player.inventory.add_item(Item(ItemType::POTATO_SEED, Quality::BASE), 5);

      player.inventory.add_item(Item(ItemType::PUMPKIN_SEED, Quality::BASE), 5);
      break;

    case BundleType::ANIMALS:
      reward_animal_unlocked(player, AnimalType::COW);
      reward_animal_unlocked(player, AnimalType::CHICKEN);
      reward_animal_unlocked(player, AnimalType::CHICKEN);
      break;

    default:
      break;
    }
  }
}

bool Game::spawn_reward_animal_unlocked(AnimalType type) {
  const int limit =
      type == AnimalType::COW ? config.max_cows : config.max_chickens;

  if (count_animals_unlocked(type) >= limit) {
    return false;
  }

  for (int y = 0; y < farm->height(); ++y) {
    for (int x = 0; x < farm->width(); ++x) {

      if (!can_place_object_unlocked({ZoneId::FARM_ZONE, x, y})) {
        continue;
      }

      CellPos pos{x, y};

      std::unique_ptr<Animal> animal;

      if (type == AnimalType::COW) {
        animal = std::make_unique<Cow>(pos, config.cow_production_days);
      } else {
        animal = std::make_unique<Chicken>(pos, config.chicken_production_days);
      }

      animals.emplace(next_animal_id, std::move(animal));

      ++next_animal_id;

      return true;
    }
  }

  return false;
}

void Game::reward_animal_unlocked(Player &player, AnimalType type) {
  if (spawn_reward_animal_unlocked(type)) {
    return;
  }

  const ItemType item = type == AnimalType::COW ? ItemType::COW_SPAWN_EGG
                                                : ItemType::CHICKEN_SPAWN_EGG;

  player.coins += item_catalog.get_buy_price(item).value();
}

void Game::reward_fight_unlocked() {
  if (!community_center.should_reward_fight()) {
    return;
  }

  const int health_bonus = max_health / 4;
  const int energy_bonus = max_energy / 4;

  max_health += health_bonus;
  max_energy += energy_bonus;

  for (auto &[name, player] : players) {
    if (!player.unconscious) {
      player.health += health_bonus;
      player.energy += energy_bonus;
    }
  }

  community_center.mark_fight_reward_given();
  completed_bundle_events.push_back(BundleType::FIGHT);
}

std::vector<BundleType> Game::take_completed_bundles() {
  std::lock_guard<std::mutex> lock(mtx);

  std::vector<BundleType> events;

  events.swap(completed_bundle_events);

  return events;
}

bool Game::cheat_health(int client_id, int health) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end() || clock.is_finished() ||
      health < 0 || health > max_health) {
    return false;
  }

  Player &player = players.at(client_it->second);

  player.health = health;

  player.unconscious = (player.health == 0 || player.energy == 0);

  check_day_end_unlocked();

  return true;
}

bool Game::cheat_energy(int client_id, int energy) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end() || clock.is_finished() ||
      energy < 0 || energy > max_energy) {
    return false;
  }

  Player &player = players.at(client_it->second);

  player.energy = energy;

  player.unconscious = (player.health == 0 || player.energy == 0);

  check_day_end_unlocked();

  return true;
}

bool Game::cheat_crops(int client_id) {
    std::lock_guard<std::mutex> lock(mtx);

    if (connected_clients.find(client_id) ==
            connected_clients.end() ||
        clock.is_finished()) {
        return false;
    }

    for (auto& [pos, plot] : farm_plots) {
        plot.water_all();
    }

    return true;
}

bool Game::cheat_animals(int client_id) {
    std::lock_guard<std::mutex> lock(mtx);

    if (connected_clients.find(client_id) ==
            connected_clients.end() ||
        clock.is_finished()) {
        return false;
    }

    for (auto& [id, animal] : animals) {
        animal->prepare_product();
    }

    return true;
}

bool Game::cheat_next_level(int client_id) {
    std::lock_guard<std::mutex> lock(mtx);

    auto client_it = connected_clients.find(client_id);

    if (client_it == connected_clients.end() || clock.is_finished()) {
        return false;
    }

    Player& player = players.at(client_it->second);

    if (player.unconscious || player.zone.kind != ZoneId::Kind::CAVE_LEVEL) {
        return false;
    }

    const auto zone = world->zone(player.zone);

    if (!zone) {
        return false;
    }

    for (const Portal& portal : zone->get_portals()) {
        if (portal.destination.kind == ZoneId::Kind::CAVE_LEVEL &&
            portal.destination.level == player.zone.level + 1) {

            traverse_portal_unlocked(client_it->second, player, portal);
            check_day_end_unlocked();
            return true;
        }
    }

    return false;
}

bool Game::sleep_unlocked(Player& player, const ObjectPos& pos) {
    if (!near_object_unlocked(player, pos)) {
        return false;
    }

  player.x = shared_bed_position.first;
  player.y = shared_bed_position.second;

  return true;
}

bool Game::cheat_coins(int client_id, int amount) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end() || clock.is_finished()) {
    return false;
  }

  Player &player = players.at(client_it->second);

  int max_coins = std::numeric_limits<int>::max();

  if (amount > max_coins - player.coins) {
    player.coins = max_coins;
  } else {
    player.coins = std::max(0, player.coins + amount);
  }

  return true;
}

bool Game::complete_bundle_unlocked(BundleType type) {
    if (!community_center.complete_bundle(type)) {
        return false;
    }

    if (type == BundleType::FIGHT) {
        reward_fight_unlocked();
        return true;
    }

    if (type == BundleType::MONEY) {
        market_bonus_day = clock.get_day() + 1;
    } else {
        reward_item_bundle_unlocked(type);
    }

    completed_bundle_events.push_back(type);

    return true;
}

bool Game::cheat_bundle(int client_id, BundleType type) {
    std::lock_guard<std::mutex> lock(mtx);

    if (connected_clients.find(client_id) ==
            connected_clients.end() ||
        clock.is_finished()) {
        return false;
    }

    return complete_bundle_unlocked(type);
}

bool Game::cheat_bundles(int client_id) {
    std::lock_guard<std::mutex> lock(mtx);

    if (connected_clients.find(client_id) == connected_clients.end() ||
        clock.is_finished()) {
        return false;
    }

    const BundleType types[] = {
        BundleType::CROPS,
        BundleType::METALS,
        BundleType::ANIMALS,
        BundleType::FIGHT,
        BundleType::MONEY
    };

    bool changed = false;

    for (BundleType type : types) {
        if (complete_bundle_unlocked(type)) {
            changed = true;
        }
    }

    return changed;
}

InteractionResult Game::interact(int client_id, int x, int y) {
  std::lock_guard<std::mutex> lock(mtx);

  auto client_it = connected_clients.find(client_id);

  if (client_it == connected_clients.end() || clock.is_finished()) {
    return {};
  }

  Player &player = players.at(client_it->second);

  if (player.unconscious) {
    return {};
  }

  const auto zone = world->zone(player.zone);

  if (!zone || x < 0 || y < 0 || x >= zone->width() || y >= zone->height()) {
    return {};
  }

  const ObjectPos pos{player.zone, x, y};

  // Interaccion con la cama
  if (player.zone == ZoneId::HOUSE_ZONE &&
      x == static_cast<int>(shared_bed_position.first) &&
      y == static_cast<int>(shared_bed_position.second)) {

    return {sleep_unlocked(player, pos)};
  }

  // Interaccion con cofres
  if (chests.find(pos) != chests.end()) {
    if (!open_chest_unlocked(client_id, x, y)) {
      return {false, std::nullopt, "Cannot open this chest"};
    }

    return {true};
  }
  
  // Interaccion con cofres abandonados
  if (abandoned_chests.find(pos) != abandoned_chests.end()) {
      return loot_abandoned_chest_unlocked(player, pos);
  }

  // Interaccion con comerciantes
  if (player.zone == ZoneId::VILLAGE_ZONE) {
    // como zone es un objeto zone lo queremos convertir en villagezone
    //  por lo tanto usamos static_pointer_cast, porque sino no podriamos
    //  hacer village->merchants()
    auto village = std::static_pointer_cast<const VillageZone>(zone);

    for (const auto &merchant : village->merchants()) {
      if (static_cast<int>(merchant.x) == x &&
          static_cast<int>(merchant.y) == y) {

        if (!interact_with_merchant_unlocked(client_id, merchant.type)) {
          return {false, std::nullopt, "You can't interact with this NPC"};
        }

        return {true, merchant.type};
      }
    }
  }

  // Interaccion con el centro comunitario
  if (player.zone == ZoneId::COMMUNITY_CENTER_ZONE &&
      bundle_at_unlocked(x, y)) {

    if (!open_bundle_unlocked(client_id, x, y)) {
      return {false, std::nullopt, "Cannot open this bundle"};
    }

        return {true};
    }

    // Interaccion con otros jugadores
    const auto receiver = player_interact_unlocked(client_id, player, x, y);

    if (receiver) {
        if (!offer_gift_unlocked(client_id, *receiver)) {
            return {false, std::nullopt,
                    "Cannot offer gift to this player"};
        }

        return {true};
    }

  if (player.zone == ZoneId::FARM_ZONE) {

    // Interaccion con animales
    for (const auto &[id, animal] : animals) {
      CellPos cell = animal->get_position();

      if (cell.x == x && cell.y == y) {
        if (!collect_animal_product_unlocked(client_id, id)) {
          return {false, std::nullopt, "Cannot collect animal product"};
        }

        return {true};
      }
    }

    // Cosechar cultivos maduros
    auto plot_it = farm_plots.find(CellPos{x, y});

    if (plot_it != farm_plots.end()) {
      const Crop *crop = plot_it->second.get_crop();

      if (crop && crop->is_ready_to_harvest()) {
        return {harvest_crop_unlocked(client_id, x, y)};
      }
    }
  }

  // Obtengo el objeto seleccionado
  const auto &slots = player.inventory.get_stacks();

  if (player.selected_slot < 0 ||
      static_cast<size_t>(player.selected_slot) >= slots.size() ||
      !slots[player.selected_slot]) {
    return {};
  }

  const ItemType type = slots[player.selected_slot]->get_item().get_type();

  // Trabajar la tierra
  if (type == ItemType::SHOVEL) {
    return {till_soil_unlocked(client_id, x, y)};
  }

  // Regar
  if (type == ItemType::WATERING_CAN) {
    return {water_crop_unlocked(client_id, x, y)};
  }

  // Plantar semillas
  if (crop_type_for_seed(type)) {
    return {plant_seed_unlocked(client_id, x, y)};
  }

  // Colocar objetos y animales
  if (type == ItemType::CHEST || type == ItemType::COW_SPAWN_EGG ||
      type == ItemType::CHICKEN_SPAWN_EGG || is_decoration(type)) {

    if (!place_object_unlocked(client_id, x, y)) {
      return {false, std::nullopt, "You cannot place this object here"};
    }

    return {true};
    }

    // Minar piedras
    if (type == ItemType::PICKAXE &&
        player.zone.kind == ZoneId::Kind::CAVE_LEVEL) {
        return mine_ore_unlocked(client_id, x, y);
    }

  // Atacar
  if (type == ItemType::SWORD && player.zone.kind == ZoneId::Kind::CAVE_LEVEL) {
    return {attack_unlocked(client_id)};
  }

  return {};
}

// Determina si un objeto puede ser regalado segun su tipo.
// Todos los objetos son regalables excepto las herramientas
// de trabajo y la cama.
bool Game::is_giftable(ItemType type) const {
    return type != ItemType::PICKAXE &&
           type != ItemType::WATERING_CAN &&
           type != ItemType::SHOVEL &&
           type != ItemType::SWORD &&
           type != ItemType::BED;
}

// Verifica que una oferta de regalo siga siendo valida.
// Ambos jugadores deben estar conectados, conscientes, cerca
// entre si y en la misma zona, y el dia no debe haber terminado.
// Ademas, el stack original del emisor debe conservar el mismo
// tipo de objeto, calidad y cantidad que al momento de ofrecerlo.
// Se utiliza al crear, aceptar y cancelar regalos pendientes.
bool Game::gift_available_unlocked(const Gift& gift,
        const std::string& receiver_name) const {

    if (clock.is_finished() ||
        !is_connected_unlocked(gift.sender) ||
        !is_connected_unlocked(receiver_name)) {
        return false;
    }

    const Player& sender = players.at(gift.sender);
    const Player& receiver = players.at(receiver_name);

    if (sender.unconscious || receiver.unconscious) {
        return false;
    }

    const ObjectPos pos{
        receiver.zone,
        static_cast<int>(receiver.x),
        static_cast<int>(receiver.y)
    };

    if (!near_object_unlocked(sender, pos)) {
        return false;
    }

    const auto& slots = sender.inventory.get_stacks();
    const int index = gift.slot_index;

    if (index < 0 ||
        static_cast<size_t>(index) >= slots.size() ||
        !slots[index]) {
        return false;
    }

    const Stack& current = *slots[index];

    return current.get_item() == gift.stack.get_item() &&
           current.get_quantity() == gift.stack.get_quantity();
}

// Crea una oferta de regalo utilizando el objeto seleccionado en el inventario del emisor.
// Verifica que el objeto sea regalable, que el receptor no tenga
// otro regalo pendiente y que disponga de espacio en su inventario.
// Guarda una copia del stack original y asigna un identificador unico a la oferta.
// No modifica los inventarios hasta que el receptor acepte.
// Se llama con el mutex de Game previamente adquirido.
bool Game::offer_gift_unlocked(int client_id, const std::string& receiver_name) {
    auto it = connected_clients.find(client_id);

    if (it == connected_clients.end() ||
        it->second == receiver_name ||
        !is_connected_unlocked(receiver_name)) {
        return false;
    }

    close_unavailable_gifts_unlocked();

    const Player& sender = players.at(it->second);
    Player& receiver = players.at(receiver_name);

    if (receiver.pending_gift) {
        return false;
    }

    const auto& slots = sender.inventory.get_stacks();
    const int index = sender.selected_slot;

    if (index < 0 ||
        static_cast<size_t>(index) >= slots.size() ||
        !slots[index]) {
        return false;
    }

    const Stack& stack = *slots[index];
    const Item item = stack.get_item();

    if (!is_giftable(item.get_type())) {
        return false;
    }

    Gift gift{
        .id = next_gift_id,
        .sender = it->second,
        .slot_index = index,
        .stack = stack
    };

    if (!gift_available_unlocked(gift, receiver_name) ||
        !receiver.inventory.can_add_item(item, 1)) {
        return false;
    }

    receiver.pending_gift = gift;
    next_gift_id++;

    return true;
}

// Procesa la aceptacion o el rechazo de un regalo pendiente.
// Verifica que el identificador recibido corresponda a la oferta
// actual del receptor, evitando procesar respuestas antiguas.
// Una vez identificada la oferta, la elimina del estado pendiente.
// Si el receptor acepta, vuelve a validar el regalo y transfiere
// una unidad del inventario del emisor al del receptor.
// Si lo rechaza, no modifica ninguno de los inventarios.
bool Game::respond_gift(int client_id, int gift_id, bool accepted) {
    std::lock_guard<std::mutex> lock(mtx);

    auto it = connected_clients.find(client_id);

    if (it == connected_clients.end()) {
        return false;
    }

    Player& receiver = players.at(it->second);

    if (!receiver.pending_gift ||
        receiver.pending_gift->id != gift_id) {
        return false;
    }

    Gift gift = *receiver.pending_gift;

    receiver.pending_gift.reset();

    if (!accepted) {
        return true;
    }

    if (!gift_available_unlocked(gift, it->second)) {
        return false;
    }

    Player& sender = players.at(gift.sender);

    return sender.inventory.transfer_item(
        receiver.inventory,
        gift.slot_index,
        RemoveMode::ONE
    );
}

// Recorre los jugadores y elimina las ofertas de regalos que
// dejaron de ser validas debido a cambios en el estado del juego,
// la desconexion de un jugador o la modificacion del stack original.
// No es necesario devolver objetos al emisor, ya que estos
// permanecen en su inventario hasta que el regalo es aceptado.
void Game::close_unavailable_gifts_unlocked() {
    // Cancelo los regalos pendientes invalidos
    for (auto& [name, player] : players) {

        if (player.pending_gift &&
            !gift_available_unlocked(*player.pending_gift, name)) {

            player.pending_gift.reset();
        }
    }
}

void Game::create_abandoned_chests() {
    abandoned_chests.clear();

    for (const auto& [id, zone] : world->zones_data()) {

        if (id.kind != ZoneId::Kind::CAVE_LEVEL) {
            continue;
        }

        for (const auto& element : zone->get_static_elements()) {

            if (element.type == StaticElementType::ABANDONED_CHEST) {

                const ObjectPos pos{
                    id,
                    element.cell.first,
                    element.cell.second
                };

                abandoned_chests.emplace(pos, rng.range(100, 200));
            }
        }
    }
}

InteractionResult Game::loot_abandoned_chest_unlocked(
        Player& player, const ObjectPos& pos) {
    auto it = abandoned_chests.find(pos);

    if (it == abandoned_chests.end()) {
        return {};
    }

    if (!near_object_unlocked(player, pos)) {
        return {false, std::nullopt, "Chest is too far"};
    }

    if (it->second == 0) {
        return {false, std::nullopt, "Chest is empty"};
    }

    player.coins += it->second;
    it->second = 0;

    return {true};
}