
#ifndef MESSAGES_H
#define MESSAGES_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <optional>
#include "character_appearance.h"
#include "item_types.h"
#include "zone.h"
#include "merchant_pos.h"
#include "animal_types.h"
#include "bundle_types.h"

enum class DayFinished : uint8_t {
    NOT_FINISHED = 0,
    FINISHED = 1
};

enum class ActionType : uint8_t {
    NULL_ACTION = 0,
    CREATE_GAME = 1,
    JOIN_GAME = 2,
    MOVE = 3,
    DISCONNECT = 4,
    CHAT = 6,
    LIST_GAMES = 7,
    CONFIRM_NEXT_DAY = 8,
    SELECT_SLOT = 9,
    ENABLE_MULTIPLAYER = 10,
    USERNAME = 11,
    CLOSE_CHEST = 19,
    DEPOSIT_ITEM = 20,
    WITHDRAW_ITEM = 21,
    CLOSE_BUNDLE = 24,
    DONATE_ITEM = 25,
    DONATE_MONEY = 26,
    INTERACT = 27,
    LIST_MAPS = 28,
    RESPOND_GIFT = 29
};

enum class EnemyKind : uint8_t {
  SKELETON = 1,
  ORC = 2,
  VAMPIRE = 3,
  SKULL = 4
};

enum class EnemyVariant : uint8_t {
  NONE,
  FEMALE_VAMPIRE,
  MALE_VAMPIRE,
  BLUE_FLAME,
  GREEN_FLAME
};

struct AnimalState {
    int id;
    AnimalType type;
    uint16_t cell_x;
    uint16_t cell_y;
    bool has_product;
};

enum class ClientState : uint8_t {
  PLAYING,
  DAY_ENDED,
  WAITING_OTHER_PLAYERS
};

struct EnemyState {
  EnemyKind kind;
  float x;
  float y;
  int health;
  int max_health;
  EnemyVariant variant;
  bool frenzy;
};

struct ProjectileState {
  EnemyVariant variant;
  float x;
  float y;
};

enum class Direction : uint8_t {
  DEFAULT = 0,
  UP = 1,
  DOWN = 2,
  LEFT = 3,
  RIGHT = 4
};

enum class MessageType : uint8_t {
  GAME_CREATED = 1,
  GAME_JOINED = 2,
  GAME_STATE = 3,
  ERROR = 4,
  CHAT_MESSAGE = 5,
  GAMES_LIST = 6,
  WORLD_INFO = 7,
  MULTIPLAYER_ENABLED = 8,
  USERNAME = 9,
  MAPS_LIST = 10
};

struct PlacedObjectState {
    uint16_t cell_x;
    uint16_t cell_y;
    ItemType type;
};

struct MapPlayerState {
    std::string player_name;
    float x;
    float y;
    ZoneId zone;
};

struct PlayerState {
    std::string player_name;
    float x;
    float y;
    int health;
    int max_health;
    int energy;
    int max_energy;
    bool unconscious;
    CharacterAppearance appearance;
    Direction facing = Direction::DOWN;


    PlayerState(std::string name, float x, float y,
                int health, int max_health, int energy, int max_energy, bool unconscious,
              CharacterAppearance appearance, Direction facing):
        player_name(std::move(name)), x(x), y(y), health(health), max_health(max_health), 
        energy(energy), max_energy(max_energy), unconscious(unconscious), appearance(appearance), facing(facing) {}

    /*
    // -- TEMPORAL, solo para que compile hasta que el server guarde el estado del CharacterAppearance en game.h
    PlayerState(std::string name, float x, float y,
                int health, int max_health, bool unconscious):
        player_name(std::move(name)), x(x), y(y),
        health(health), max_health(max_health), unconscious(unconscious), appearance(CharacterAppearance{}) {}
    // --
    */

    PlayerState() = default;
};

struct InventorySlotState {
    uint8_t index;
    ItemType type;
    Quality quality;
    uint8_t quantity;
};

struct ChestState {
    uint16_t cell_x;
    uint16_t cell_y;
    std::vector<InventorySlotState> slot_vector;
};

struct BundleItemState {
    ItemType type;
    int required;
    int donated;
};

struct OreState {
    uint16_t cell_x;
    uint16_t cell_y;
};

struct FightBundleState {
    bool skeletons_done = false;
    bool vampires_done = false;
    bool orcs_done = false;
    bool skull_done = false;
};

struct BundleState {
    BundleType type;
    bool completed = false;

    std::vector<BundleItemState> items;

    FightBundleState fight;

    int required_money = 0;
    int donated_money = 0;
};

struct GiftState {
    int id;
    std::string sender;
    ItemType type;
    Quality quality;
    uint8_t quantity;
};

struct InventoryState {
    uint32_t coins = 0;
    uint8_t selected_slot = 0;
    std::vector<InventorySlotState> slot_vector;
};

struct FarmPlotState {
    uint16_t cell_x = 0;
    uint16_t cell_y = 0;

    bool has_crop = false;
    ItemType crop_type = ItemType::STRAWBERRY;

    uint16_t days_grown = 0;
    uint16_t growth_days = 0;

    bool needs_water = false;
    bool ready_to_harvest = false;
};

struct TimeState {
    uint16_t day;
    uint8_t hour;
    uint8_t minute;
    bool finished;
};

enum class ChatKind : uint8_t {
    PUBLIC = 0,
    PRIVATE = 1,
    NPC = 2,
    SYSTEM = 3
};

struct ChatState {
    ChatKind kind;
    std::string sender;
    std::string text;
};

struct GameInfoForMenu {
    std::string game_code;
    std::string game_name;
    std::string owner_name;
    bool multiplayer;
    std::string player_name;
    CharacterAppearance appearance;
};

struct ServerMessage {
  MessageType type;
  std::string game_code;
  PlayerState self_player;
  ZoneId zone{};
  std::vector<PlayerState> players;
  std::vector<MapPlayerState> map_players;
  std::vector<EnemyState> enemies;
  std::vector<ProjectileState> projectiles;
  uint8_t return_code = 0;
  InventoryState inventory;
  TimeState time;
  ChatState chat;
  std::vector<GameInfoForMenu> games;
  std::vector<uint8_t> world_info;
  std::vector<std::string> maps;
  std::vector<FarmPlotState> farm_plots;
  std::vector<PlacedObjectState> placed_objects;
  std::vector<AnimalState> animals;
  std::optional<ChestState> open_chest;
  std::optional<BundleState> open_bundle;
  std::optional<GiftState> pending_gift;
  std::vector<OreState> depleted_ores;
  bool game_completed = false;
  bool multiplayer_enabled = false;
};

struct MenuRequest {
  ActionType type;
  std::string world_name = "por_defecto";
  std::string game_name;
  std::string game_code;
  std::string player_name;
  CharacterAppearance appearance;
};

struct ClientMessage {
  ActionType type;
  uint16_t game_name_len = 0;
  uint16_t player_name_len = 0;
  std::string player_name;
  Direction direction = Direction::DEFAULT;
  std::string world_name = "por_defecto";
  std::string game_name;
  CharacterAppearance appearance;
  std::string chat_text;
  std::string game_code; // momentáneo del join
  uint8_t slot_index = 0;
  uint16_t target_cell_x = 0; //posiciones en las que el jugador
  uint16_t target_cell_y = 0; //quiere realizar la accion
  RemoveMode remove_mode = RemoveMode::ONE;
  uint32_t quantity = 0;
  int gift_id = 0;
  bool accepted = false;
};

#endif
