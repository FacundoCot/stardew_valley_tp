#ifndef MAP_VISUAL_H
#define MAP_VISUAL_H

#include "../../common_src/world_serialization.h"
#include "../../common_src/zone.h"
#include "audio_manager.h"
#include "button.h"
#include "camera.h"
#include "community_center_view.h"
#include "loader.h"
#include "visual.h"
#include <SDL2pp/SDL2pp.hh>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class MapVisual {
private:
  // SDL2pp::Rect rect;
  Visual &visual;
  Loader &loader;
  SerializedWorld world;
  Camera &camera;
  AudioManager& audio;

  Button btn_clint;
  Button btn_marnie;
  Button btn_pierre;
  Button btn_robin;

  std::vector<AnimalState> animals;
  std::vector<FarmPlotState> plots;
  std::vector<PlacedObjectState> objects_placed;
  CommunityCenterView community_center;
  std::vector<OreState> depleted_ores;

  const int TILE_SIZE = 16;

  static constexpr int NPC_X = 0;
  static constexpr int NPC_Y = 0;
  static constexpr int NPC_W = 16;
  static constexpr int NPC_H = 32;

  const int CHICKEN_X = 2;
  const int CHICKEN_Y = 4;
  const int CHICKEN_w = 12;
  const int CHICKEN_H = 12;

  const int COW_X = 1;
  const int COW_Y = 12;
  const int COW_W = 25;
  const int COW_H = 20;

  const int NEW_W = 12;
  const int NEW_H = 12;

  const int GROWN_W = 16;
  const int GROWN_H = 16;

  const std::map<std::pair<ItemType, bool>, SDL2pp::Rect> crops = {
      {{ItemType::STRAWBERRY, false}, SDL2pp::Rect(35, 22, NEW_W, NEW_H)},
      {{ItemType::POTATO, false}, SDL2pp::Rect(50, 86, NEW_W, NEW_H)},
      {{ItemType::PUMPKIN, false}, SDL2pp::Rect(51, 54, NEW_W, NEW_H)},
      {{ItemType::ONION, false}, SDL2pp::Rect(51, 118, NEW_W, NEW_H)},

      {{ItemType::STRAWBERRY, true}, SDL2pp::Rect(81, 22, GROWN_W, GROWN_H)},
      {{ItemType::POTATO, true}, SDL2pp::Rect(81, 51, GROWN_W, GROWN_H)},
      {{ItemType::PUMPKIN, true}, SDL2pp::Rect(97, 81, GROWN_W, GROWN_H)},
      {{ItemType::ONION, true}, SDL2pp::Rect(81, 112, GROWN_W, GROWN_H)},
  };

  const std::map<ItemType, SDL2pp::Optional<SDL2pp::Rect>> deco = {
      // asset furnitures
      {ItemType::CHAIR, SDL2pp::Rect(0, 0, 16, 32)},
      {ItemType::FLOWERS_1, SDL2pp::Rect(223, 688, 16, 32)},
      {ItemType::FLOWERS_2, SDL2pp::Rect(0, 688, 16, 32)},
      {ItemType::STATUE, SDL2pp::Rect(400, 642, 16, 32)},
      {ItemType::POTTED_PLANT, SDL2pp::Rect(675, 680, 16, 32)},
      {ItemType::ARMCHAIR, SDL2pp::Rect(0, 254, 47, 38)},

      // aset misc
      {ItemType::BEAM, SDL2pp::NullOpt},
      {ItemType::BARREL_CLOSED, SDL2pp::NullOpt},
      {ItemType::BARREL_WATER, SDL2pp::NullOpt},
      {ItemType::BARREL_SWORDS, SDL2pp::NullOpt},
      {ItemType::CRATE_1, SDL2pp::NullOpt},
      {ItemType::CRATE_2, SDL2pp::NullOpt},
      {ItemType::WELL, SDL2pp::NullOpt},
      {ItemType::CHEST, SDL2pp::NullOpt},

      {ItemType::STRAWBERRY, SDL2pp::Rect(113, 17, 14, 14)},
      {ItemType::PUMPKIN, SDL2pp::Rect(113, 49, 14, 14)},
      {ItemType::ONION, SDL2pp::Rect(113, 17, 14, 14)},
      {ItemType::POTATO, SDL2pp::Rect(113, 113, 14, 14)},
  };

  const SerializedZone &get_zone(ZoneId &kind);
  std::pair<std::optional<SDL2pp::Rect>, SDL2pp::Texture&> get_item_rect(const StaticElementType& type);

  // house
  void draw_house(const SerializedZone &zone);

  // farm
  void draw_farm(const SerializedZone &zone);
  void draw_animals();
  void draw_crops();
  void draw_decoration();
  SDL2pp::Texture &get_deco_tex(const ItemType &item);

  // village
  void draw_village(const SerializedZone &zone);
  void draw_cave_level(const SerializedZone &zone);
  void draw_community_center(const SerializedZone &zone);
  bool is_ore_depleted(const int& x, const int& y);

public:
  explicit MapVisual(Visual &visual, Loader &loader, SerializedWorld &&world,
                     Camera &camera, AudioManager& audio);
  void draw_map(ZoneId &zone);
  void draw_bundle_interface();
  bool is_money_bundle() const;
  uint32_t get_player_coins() const;
  std::optional<std::pair<uint16_t, uint16_t>>
  get_mouse_event(const SDL_Event &e);
  void update(const ServerMessage &msg);
  bool has_open_bundle() const;
  void close_bundle();
  bool handle_bundle_mouse_event(const SDL_Event &e);
  uint8_t get_selected_slot() const;
};

#endif
