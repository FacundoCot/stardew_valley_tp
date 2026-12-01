#include "loader.h"
#include "../../common_src/custom_error.h"
#include <SDL2pp/SDL2pp.hh>
#include <SDL2pp/Surface.hh>
#include <SDL2pp/Texture.hh>
#include <format>
#include <map>
#include <string>

Loader::Loader(SDL2pp::Renderer &renderer_rcv) : renderer(renderer_rcv) {
  load_everything();
}

void Loader::load_texture(const std::string &asset_name,
                          const std::string &path) {
  try {
    SDL2pp::Surface surface(path);
    assets.emplace(asset_name, SDL2pp::Texture(renderer, surface));
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
  }
}

SDL2pp::Texture &Loader::get_texture(const std::string &name) {
  auto t = assets.find(name);

  if (t == assets.end()) {
    throw AssetNotFound("Error at Loader: Asset with name: " + name +
                        " is not found.");
  }

  return t->second;
}

void Loader::load_everything() {
  load_texture("clock", "client_src/data/clock.png");
  load_texture("Inventory", "client_src/data/InventorySlots.png");
  load_texture("pickaxe", "client_src/data/pickaxe.png");
  load_texture("shovel", "client_src/data/shovel.png");
  load_texture("sword", "client_src/data/sword.png");
  load_texture("watering_can", "client_src/data/assets/Misc/town.png");
  load_texture("bed", "client_src/data/Single_Bed.png");
  load_texture("shirts",
               "client_src/data/assets/Characters/StardewValley/shirts.png");
  load_texture("pants",
               "client_src/data/assets/Characters/StardewValley/pants.png");
  load_texture("hats",
               "client_src/data/assets/Characters/StardewValley/hats.png");
  load_texture(
      "hair", "client_src/data/assets/Characters/StardewValley/hairstyles.png");
  load_texture("bodies",
               "client_src/data/assets/Characters/StardewValley/bodies.png");
  load_texture("ground", "client_src/data/assets/Farm/Environment/ground.png");
  load_texture("grass", "client_src/data/grass.png");
  load_texture("cabin", "client_src/data/cabin_final.png");
  load_texture("tree1", "client_src/data/assets/Misc/tree2/tree1.png");
  load_texture("rock", "client_src/data/assets/Misc/rock.png");
  load_texture(
      "portal",
      "client_src/data/assets/Farm/Environment/Tilesets_Furniture.png");
  load_texture("menu_in_game", "client_src/data/menu/woodTemplate.png");
  load_texture("exit", "client_src/data/menu/salir.png");
  load_texture("btn_confirm_day", "client_src/data/next_day_button.jpg");
  load_texture("enable", "client_src/data/menu/enable_button.jpg");
  load_texture("empty", "client_src/data/menu/empty_button.jpg");
  load_texture("btn_chat", "client_src/data/assets/Misc/expression_chat.png");
  load_texture("clint", "client_src/data/assets/Market/NPCs/NPC_Clint.png");
  load_texture("marnie", "client_src/data/assets/Market/NPCs/NPC_Marnie.png");
  load_texture("pierre", "client_src/data/assets/Market/NPCs/NPC_Pierre.png");
  load_texture("robin", "client_src/data/assets/Market/NPCs/NPC_Robin.png");
  load_texture("crops", "client_src/data/assets/Farm/Crops/Spring Crops.png");
  load_texture("chicken",
               "client_src/data/assets/Farm/Animals/Baby Chicken Yellow.png");
  load_texture("cow_egg", "client_src/data/assets/Farm/Animals/egg.png");
  load_texture("cow",
               "client_src/data/assets/Farm/Animals/Female Cow Brown.png");
  load_texture("milk", "client_src/data/assets/Farm/Animals/milk.png");
  load_texture(
      "furnitures",
      "client_src/data/assets/Farm/Environment/Tilesets_Furniture.png");

  load_texture("barrel_water",
               "client_src/data/assets/Misc/spr_deco_barrel_water.png");
  load_texture("barrel_swords",
               "client_src/data/assets/Misc/spr_deco_barrel_swords.png");
  load_texture("barrel_closed",
               "client_src/data/assets/Misc/spr_deco_barrel_closed.png");
  load_texture("well", "client_src/data/assets/Misc/spr_deco_well.png");
  load_texture("crate_1", "client_src/data/assets/Misc/spr_deco_crate_01.png");
  load_texture("crate_2", "client_src/data/assets/Misc/spr_deco_crate_02.png");
  load_texture("beam", "client_src/data/assets/Misc/spr_deco_beam.png");
  load_texture("community_center", "client_src/data/assets/Market/Community "
                                   "Center/ComunityCenter_Offerings.png");

  load_texture("end_screen", "client_src/data/end_screen.jpeg");
  load_texture("chest", "client_src/data/assets/Caverns/items and trap_animation/chest/chest_4.png");
  load_texture("ore", "client_src/data/assets/Caverns/Mining/ore.png");
}

void Loader::load_map_textures(SerializedWorld &world) {
  for (const SerializedZone &z : world.zones) {
    for (const SerializedVisualTile &v_tile : z.visual_tiles) {
      const std::string &path = v_tile.sheet;
      if (assets.count(path) == 0) {
        std::string relative_path = "client_src/data/assets/";
        load_texture(path, relative_path + path);
      }
    }
  }
}
