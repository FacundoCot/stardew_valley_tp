#ifndef INVENTORY_H
#define INVENTORY_H

#include "../../common_src/messages.h"
#include "SDL2pp/Optional.hh"
#include "SDL2pp/Texture.hh"
#include "loader.h"
#include "visual.h"
#include <vector>

struct InventorySlot {

  uint8_t id;
  bool is_selected = false;

  bool is_empty = true;
  ItemType type;
  Quality quality;
  uint8_t quantity;
};

struct ItemSprite {
  std::string sheet;
  SDL2pp::Optional<SDL2pp::Rect> src;
};

class Inventory {
private:
  SDL2pp::Texture &texture_inventory;
  std::vector<InventorySlot> slots;

  uint32_t coins;

  int x_inv_slot = 0;
  int y_inv_slot = 64;
  int w_inv_slot = 15;
  int h_inv_slot = 15;

  int scale = 3;
  int margin = 20;

  int CROPS_W = 14;
  int CROPS_H = 14;

  int SEED_W = 8;
  int SEED_H = 8;

  const std::map<std::pair<ItemType, Quality>, ItemSprite> item_sprites = {
      {{ItemType::PICKAXE, Quality::BASE}, {"pickaxe", SDL2pp::NullOpt}},
      {{ItemType::SHOVEL, Quality::BASE}, {"shovel", SDL2pp::NullOpt}},
      {{ItemType::SWORD, Quality::BASE}, {"sword", SDL2pp::NullOpt}},
      {{ItemType::WATERING_CAN, Quality::BASE},
       {"watering_can", SDL2pp::Rect(673, 705, 12, 14)}},

      // potato
      {{ItemType::POTATO, Quality::BASE},
       {"crops", SDL2pp::Rect(128, 81, CROPS_W, CROPS_H)}},
      {{ItemType::POTATO, Quality::GOOD},
       {"crops", SDL2pp::Rect(145, 81, CROPS_W, CROPS_H)}},
      {{ItemType::POTATO, Quality::EXCELLENT},
       {"crops", SDL2pp::Rect(162, 81, CROPS_W, CROPS_H)}},
      {{ItemType::POTATO, Quality::INCREDIBLE},
       {"crops", SDL2pp::Rect(177, 81, CROPS_W, CROPS_H)}},
      {{ItemType::POTATO, Quality::PERFECT},
       {"crops", SDL2pp::Rect(128, 81, CROPS_W, CROPS_H)}},
      {{ItemType::POTATO_SEED, Quality::BASE},
       {"crops", SDL2pp::Rect(3, 87, SEED_W, SEED_H)}},

      // strawberry
      {{ItemType::STRAWBERRY, Quality::BASE},
       {"crops", SDL2pp::Rect(128, 17, CROPS_W, CROPS_H)}},
      {{ItemType::STRAWBERRY, Quality::GOOD},
       {"crops", SDL2pp::Rect(145, 17, CROPS_W, CROPS_H)}},
      {{ItemType::STRAWBERRY, Quality::EXCELLENT},
       {"crops", SDL2pp::Rect(162, 17, CROPS_W, CROPS_H)}},
      {{ItemType::STRAWBERRY, Quality::INCREDIBLE},
       {"crops", SDL2pp::Rect(177, 17, CROPS_W, CROPS_H)}},
      {{ItemType::STRAWBERRY, Quality::PERFECT},
       {"crops", SDL2pp::Rect(128, 17, CROPS_W, CROPS_H)}},
      {{ItemType::STRAWBERRY_SEED, Quality::BASE},
       {"crops", SDL2pp::Rect(2, 23, SEED_W, SEED_H)}},

      // onion
      {{ItemType::ONION, Quality::BASE},
       {"crops", SDL2pp::Rect(128, 113, CROPS_W, CROPS_H)}},
      {{ItemType::ONION, Quality::GOOD},
       {"crops", SDL2pp::Rect(145, 113, CROPS_W, CROPS_H)}},
      {{ItemType::ONION, Quality::EXCELLENT},
       {"crops", SDL2pp::Rect(162, 113, CROPS_W, CROPS_H)}},
      {{ItemType::ONION, Quality::INCREDIBLE},
       {"crops", SDL2pp::Rect(177, 113, CROPS_W, CROPS_H)}},
      {{ItemType::ONION, Quality::PERFECT},
       {"crops", SDL2pp::Rect(128, 113, CROPS_W, CROPS_H)}},
      {{ItemType::ONION_SEED, Quality::BASE},
       {"crops", SDL2pp::Rect(4, 118, SEED_W, SEED_H)}},

      // pumpkin
      {{ItemType::PUMPKIN, Quality::BASE},
       {"crops", SDL2pp::Rect(128, 48, CROPS_W, CROPS_H)}},
      {{ItemType::PUMPKIN, Quality::GOOD},
       {"crops", SDL2pp::Rect(145, 48, CROPS_W, CROPS_H)}},
      {{ItemType::PUMPKIN, Quality::EXCELLENT},
       {"crops", SDL2pp::Rect(162, 48, CROPS_W, CROPS_H)}},
      {{ItemType::PUMPKIN, Quality::INCREDIBLE},
       {"crops", SDL2pp::Rect(177, 48, CROPS_W, CROPS_H)}},
      {{ItemType::PUMPKIN, Quality::PERFECT},
       {"crops", SDL2pp::Rect(128, 48, CROPS_W, CROPS_H)}},
      {{ItemType::PUMPKIN_SEED, Quality::BASE},
       {"crops", SDL2pp::Rect(3, 55, SEED_W, SEED_H)}},

      // animal
      {{ItemType::CHICKEN_SPAWN_EGG, Quality::BASE},
       {"chicken", SDL2pp::Rect(4, 38, 9, 9)}},
      {{ItemType::COW_SPAWN_EGG, Quality::BASE}, {"cow_egg", SDL2pp::NullOpt}},
      {{ItemType::MILK, Quality::BASE}, {"milk", SDL2pp::NullOpt}},
      {{ItemType::EGG, Quality::BASE}, {"chicken", SDL2pp::Rect(4, 38, 9, 9)}},

      // deco
      {{ItemType::CHAIR, Quality::BASE},
       {"furnitures", SDL2pp::Rect(0, 0, 16, 32)}},
      {{ItemType::FLOWERS_1, Quality::BASE},
       {"furnitures", SDL2pp::Rect(223, 688, 16, 32)}},
      {{ItemType::FLOWERS_2, Quality::BASE},
       {"furnitures", SDL2pp::Rect(0, 688, 16, 32)}},
      {{ItemType::STATUE, Quality::BASE},
       {"furnitures", SDL2pp::Rect(400, 642, 16, 32)}},
       {{ItemType::ARMCHAIR, Quality::BASE},
       {"furnitures", SDL2pp::Rect(0, 254, 47, 38)}},
       {{ItemType::POTTED_PLANT, Quality::BASE},
       {"furnitures", SDL2pp::Rect(675, 680, 16, 32)}},

      // aset misc
      {{ItemType::BEAM, Quality::BASE}, {"beam", SDL2pp::NullOpt}},
      {{ItemType::BARREL_CLOSED, Quality::BASE},
       {"barrel_closed", SDL2pp::NullOpt}},
      {{ItemType::BARREL_WATER, Quality::BASE},
       {"barrel_water", SDL2pp::NullOpt}},
      {{ItemType::BARREL_SWORDS, Quality::BASE},
       {"barrel_swords", SDL2pp::NullOpt}},
      {{ItemType::CRATE_1, Quality::BASE}, {"crate_1", SDL2pp::NullOpt}},
      {{ItemType::CRATE_2, Quality::BASE}, {"crate_2", SDL2pp::NullOpt}},
      {{ItemType::WELL, Quality::BASE}, {"well", SDL2pp::NullOpt}},

      //other 
      {{ItemType::CHEST, Quality::BASE}, {"chest", SDL2pp::NullOpt}},
      {{ItemType::SILVER, Quality::BASE}, {"chest", SDL2pp::Rect(100, 17, 11, 11)}},
      {{ItemType::COAL, Quality::BASE}, {"chest", SDL2pp::Rect(99, 48, 11, 11)}},
      {{ItemType::LAPIS_LAZULI, Quality::BASE}, {"chest", SDL2pp::Rect(99, 80, 11, 11)}},
      {{ItemType::GOLD, Quality::BASE}, {"chest", SDL2pp::Rect(99, 112, 11, 11)}},


  };

  SDL2pp::Texture &get_texture(Loader &loader, ItemType &type);

public:
  Inventory(Loader &loader);

  void update_position(int &screen_w, int &screen_h);
  void draw_inventory(Visual &visual, Loader &loader);
  void update_from_server(const ServerMessage &msg);
  void draw_coins(Visual &visual);
  void draw_selected(Visual &visual, int &x, int &y, int &w, int &h);
  void draw_item(Visual& visual, Loader& loader, ItemType& type, Quality quality,
                const int& x, const int& y, const int& w, const int& h) const;

  std::optional<uint8_t> get_slot(Visual& visual, const int& mouse_x, const int& mouse_y) const;
};

#endif
