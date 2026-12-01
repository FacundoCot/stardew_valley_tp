#ifndef GAME_H
#define GAME_H

#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include <optional>

#include "common_src/farm_zone.h"
#include "common_src/interior_zone.h"
#include "common_src/cave_level.h"
#include "common_src/messages.h"
#include "common_src/queue.h"
#include "common_src/world.h"
#include "client_action.h"
#include "enemy.h"
#include "storage.h"
#include "game_clock.h"
#include "save_data_structs.h"
#include "common_src/character_appearance.h"
#include "game_config.h"
#include "item_catalog.h"
#include "merchant.h"
#include "common_src/cell_pos.h"
#include "farm_plot.h"
#include "enemy_config.h"
#include "random.h"
#include "drop_table.h"
#include "community_center.h"
#include "enemy_spawner.h"
#include "mining_rules.h"
#include "projectile.h"
#include "chest.h"
#include "trap.h"
#include "animal.h"
#include "gift.h"

//const int MAX_HEALTH = 100; //elim
const int WEAKENED_HEALTH_PERCENT = 20;
//const int SWORD_DAMAGE = 25; //elim
const float PLAYER_ATTACK_COOLDOWN = 0.5f;  // segundos
//const int MAX_ENERGY = 100; //elim
const int ATTACK_ENERGY_COST = 2;

inline bool is_weakened(int health, int max_health) {
    return health > 0 && health * 100 <= max_health * WEAKENED_HEALTH_PERCENT;
}

struct ObjectPos {
    ZoneId zone;
    int x;
    int y;

    // es necesario esto ya que lo voy a usar como clave de un map
    bool operator<(const ObjectPos& other) const {
        if (zone != other.zone) {
            return zone < other.zone;
        }

        if (x != other.x) {
            return x < other.x;
        }

        return y < other.y;
    }
};

struct InteractionResult {
    bool success = false;
    std::optional<MerchantType> merchant = std::nullopt;
    const char* error = nullptr;
    std::optional<std::string> message = std::nullopt;
};

struct Player {
    float x;
    float y;
    int health;
    int energy;
    bool unconscious;
    Direction facing;
    float attack_cooldown_left;
    Storage inventory{9};
    int selected_slot = 0;
    int coins;
    ZoneId zone;
    CharacterAppearance appearance;
    std::optional<MerchantType> active_merchant;
    std::optional<Gift> pending_gift;

Player(float x, float y, int health, int initial_energy,
       int initial_coins, ZoneId zone,
       CharacterAppearance appearance_param) :
    x(x), y(y), health(health), energy(initial_energy),
    unconscious(health == 0 || initial_energy == 0),
    facing(Direction::DOWN), attack_cooldown_left(0.0f),
    inventory(9), coins(initial_coins), zone(zone),
    appearance(appearance_param) {}
};

class Game {
private:
    class EnemyView;
    enum class MovementResult {
        BLOCKED,
        MOVED,
        TRANSPORTED
    };

    std::shared_ptr<const World> world;
    std::shared_ptr<const FarmZone> farm;
    std::shared_ptr<const InteriorZone> house;
    std::pair<float, float> shared_bed_position;
    GameConfig config;
    MiningRules mining;
    std::map<ObjectPos, StaticElementType> ore_index;
    std::map<ObjectPos, int> ore_hits;
    std::set<ObjectPos> depleted_ores;
    EnemyConfig enemy_config;
    ItemCatalog item_catalog;
    std::map<MerchantType, std::unique_ptr<Merchant>> merchants;
    GameClock clock;
    std::vector<std::unique_ptr<Enemy>> enemies;
    Random rng;
    DropTable drop_table;
    CommunityCenter community_center;
    std::vector<BundleType> completed_bundle_events;
    int market_bonus_day = 0;
    EnemySpawner spawner;
    std::vector<std::unique_ptr<Projectile>> projectiles;
    bool updating_world = false;        // true mientras corre update()
    bool world_cleanup_pending = false; // hay enemigos/proyectiles por borrar
    std::map<std::string, Player> players;          // nombre -> jugador
    std::map<int, std::string> connected_clients;   // client_id -> nombre
    std::set<int> ready_clients;
    bool multiplayer_enabled = false;
    mutable std::mutex mtx;
    Queue<std::shared_ptr<ClientAction>> actions;
    std::map<CellPos, FarmPlot> farm_plots;
    std::map<ObjectPos, ItemType> decorations;
    std::map<ObjectPos, Chest> chests;
    std::map<int, ObjectPos> open_bundles;
    std::vector<Trap> traps;
    //animales
    std::map<int, std::unique_ptr<Animal>> animals;
    int next_animal_id = 0;
    //los necesitamos para la recompensa del centro
    int max_health;
    int max_energy;
    int next_gift_id = 1;
    std::map<ObjectPos, int> abandoned_chests;

    std::optional<ItemType> crop_type_for_seed(ItemType seed_type);
    int generate_luck(int minimum, int maximum);
    Quality quality_from_score(int score, const GameConfig& config);
    std::vector<FarmPlotState> farm_plots_state() const;

    // Versiones SIN lock: solo se llaman con mtx ya tomado
    
    bool damage_player_unlocked(const std::string& player_name, int amount);
    bool visible_player_unlocked(ZoneId zone, float x, float y, float max_distance,
                                 EnemyWorld::Target& target) const;
    bool line_of_sight_unlocked(ZoneId zone, float x1, float y1, float x2, float y2) const;
    bool enemy_at_unlocked(ZoneId zone, float x, float y, const Enemy* ignored) const;
    bool player_at_unlocked(ZoneId zone, float x, float y) const;
    bool spawn_blocked_unlocked(ZoneId zone, int x, int y) const;
    bool remove_dead_enemies_unlocked();
    uint32_t get_initial_coins() const;
    bool add_player_unlocked(int client_id, const std::string& player_name,
                             ZoneId zone, float x, float y, const CharacterAppearance& appearance);
    void traverse_portal_unlocked(const std::string& name, Player& player, const Portal& portal);
    MovementResult move_player_unlocked(const std::string& name, Player& player,
                                        float new_x, float new_y);

    std::vector<PlayerState> snapshot(ZoneId zone, const std::string& self_name) const;
    std::vector<MapPlayerState> map_snapshot() const;
    
    std::vector<EnemyState> enemy_snapshot(ZoneId zone) const;
    std::vector<ProjectileState> projectile_snapshot(ZoneId zone) const;
    bool player_incident_near_unlocked(ZoneId zone, float x, float y, float radius) const;
    void handle_enemy_killed_unlocked(Enemy& enemy, const std::string& killer);
    InventoryState inventory_state(int client_id) const;
    TimeState time_state() const;

    void check_day_end_unlocked();
    void request_world_cleanup_unlocked();
    void clear_world_unlocked();
    bool is_connected_unlocked(const std::string& name) const;
    bool update_world_unlocked(float dt);

    // cave traps
    void create_traps();
    void apply_trap_damage_unlocked();

    
    //interacciones con npcs
    bool is_at_shared_bed_unlocked(const Player& player) const;
    bool near_merchant_unlocked(const Player& player, MerchantType merchant) const;
    void update_robin_catalog_unlocked();

    //interacciones con objetos
    bool has_placed_object_unlocked(const ObjectPos& pos) const;
    bool can_place_object_unlocked(const ObjectPos& pos) const;
    bool is_live_ore_unlocked(const ObjectPos& pos) const;
    InteractionResult mine_ore_unlocked(int client_id, int x, int y);
    void spawn_orc_herd_unlocked(const ObjectPos& stone);
    void reset_cave_ores_unlocked(int level);
    bool is_decoration(ItemType type);
    std::vector<PlacedObjectState> placed_objects_state(ZoneId zone) const;
    bool place_object_unlocked(int client_id, int x, int y);

    //cofres
    bool near_object_unlocked(const Player& player, const ObjectPos& pos) const;
    bool close_chest_unlocked(int client_id);
    void close_unavailable_chests_unlocked();
    Chest* get_open_chest_unlocked(int client_id, const Player& player);
    std::optional<ChestState> chest_state(int client_id, const Player& player) const;
    bool open_chest_unlocked(int client_id, int x, int y);

    //animales
    bool has_animal_at_unlocked(CellPos pos) const;
    int count_animals_unlocked(AnimalType type) const;
    bool place_animal_unlocked(Player& player, int slot, CellPos pos, AnimalType type);
    Animal* get_near_animal_unlocked(const Player& player, int animal_id);
    std::vector<AnimalState> animal_snapshot() const;
    bool collect_animal_product_unlocked(int client_id, int animal_id);

    // Centro comunitario
    std::optional<BundleType> bundle_at_unlocked(int x, int y) const;
    std::optional<BundleType> get_open_bundle_unlocked(
    int client_id, const Player& player) const;
    void close_unavailable_bundles_unlocked();
    int market_buy_price_unlocked(int price) const;
    int market_sell_price_unlocked(int price) const;

    void reward_item_bundle_unlocked(BundleType bundle);
    void reward_animal_unlocked(Player& player, AnimalType type);
    bool spawn_reward_animal_unlocked(AnimalType type);
    void reward_fight_unlocked();
    bool complete_bundle_unlocked(BundleType type);
    bool open_bundle_unlocked(int client_id, int x, int y);

    // Persistencia
    std::vector<ItemSaveData> save_inventory(const Storage& storage) const;
    void restore_inventory(Storage& storage,
                       const std::vector<ItemSaveData>& items,
                       const char* error_message);

    void save_players(GameSaveData& data) const;
    void save_farm_plots(GameSaveData& data) const;
    void save_decorations(GameSaveData& data) const;
    void save_chests(GameSaveData& data) const;
    void save_animals(GameSaveData& data) const;

    void restore_players(const GameSaveData& data);
    void restore_farm_plots(const GameSaveData& data);
    void restore_decorations(const GameSaveData& data);
    void restore_chests(const GameSaveData& data);
    void restore_animals(const GameSaveData& data);

    //cambios para interact
    bool attack_unlocked(int client_id);

    bool interact_with_merchant_unlocked(int client_id, MerchantType merchant);
    std::optional<std::string> player_interact_unlocked(int client_id, 
                            const Player& player, int x, int y) const;
    
    //plantaciones
    bool till_soil_unlocked(int client_id, int x, int y);
    bool plant_seed_unlocked(int client_id, int x, int y);
    bool water_crop_unlocked(int client_id, int x, int y);
    bool harvest_crop_unlocked(int client_id, int x, int y);

    bool sleep_unlocked(Player& player, const ObjectPos& pos);

    //regalos
    bool is_giftable(ItemType type) const;
    bool gift_available_unlocked(const Gift& gift, const std::string& receiver_name) const;
    void close_unavailable_gifts_unlocked();
    bool offer_gift_unlocked(int client_id, const std::string& receiver_name);

    //cofres abandonados
    void create_abandoned_chests();
    InteractionResult loot_abandoned_chest_unlocked(Player& player, const ObjectPos& pos);

public:
    explicit Game(std::shared_ptr<const World> world, const GameConfig& config,
                  const EnemyConfig& enemy_config);

    bool add_player_auto(int client_id, const std::string& player_name, const CharacterAppearance& appearance);
    bool enable_multiplayer();
    bool is_multiplayer() const;
    bool move_player(int client_id, Direction direction);
    bool remove_player(int client_id);
    bool is_empty() const;
    std::vector<int> player_ids() const;

    bool damage_player(const std::string& player_name, int amount);
    bool update(float dt);

    void add_enemy(std::unique_ptr<Enemy> enemy);

    bool all_players_ready_no_mutex() const;

    Queue<std::shared_ptr<ClientAction>>& get_actions_queue();
    std::shared_ptr<const World> get_world() const;

    ServerMessage game_state(int client_id) const;

    bool confirm_next_day(int client_id);
    bool all_players_ready() const;
    bool start_next_day_game();
    std::optional<CharacterAppearance> appearance_for(const std::string& player_name) const;
    bool player_name(int client_id, std::string& player_name) const;
    bool name_to_client_id(int& client_id, const std::string& player_name) const;
    GameSaveData get_save_data(const std::string& game_code, const std::string& game_name, 
        const std::string& owner_name, const std::string& world_name, bool multiplayer) const;
    void restore_save_data(const GameSaveData& data);
    bool select_slot(int client_id, int slot_index);
    int get_selected_slot(int client_id) const;

    //compras y ventas
    bool buy_item(int client_id, MerchantType merchant, const std::string& product, int quantity);
    bool sell_item(int client_id, MerchantType merchant, const std::string& product, int quantity);

    //npcs
    std::optional<MerchantType> get_active_merchant(int client_id) const;
    std::optional<std::string> get_merchant_catalog(int client_id) const;

    // Interacciones con cofres
    bool close_chest(int client_id);
    bool deposit_item(int client_id, int slot_index, RemoveMode mode);
    bool withdraw_item(int client_id, int slot_index, RemoveMode mode);

    // Interacciones con el centro comunitario
    bool close_bundle(int client_id);
    bool donate_item(int client_id, int slot_index);
    bool donate_money(int client_id, int quantity);
    std::vector<BundleType> take_completed_bundles();

    //cheats
    bool cheat_health(int client_id, int health);
    bool cheat_energy(int client_id, int energy);
    bool cheat_coins(int client_id, int amount);
    bool cheat_crops(int client_id);
    bool cheat_animals(int client_id);
    bool cheat_bundle(int client_id, BundleType type);
    bool cheat_bundles(int client_id);
    bool cheat_next_level(int client_id);

    //regalos
    bool respond_gift(int client_id, int gift_id, bool accepted);
    
    InteractionResult interact(int client_id, int x, int y);
};

#endif
