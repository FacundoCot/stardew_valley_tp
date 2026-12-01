#include "loader.h"
#include "../../common_src/custom_error.h"
#include "../../common_src/paths.h"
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
  load_texture("clock", DATA_DIR + "/clock.png");
  load_texture("Inventory", DATA_DIR + "/InventorySlots.png");
  load_texture("pickaxe", DATA_DIR + "/pickaxe.png");
  load_texture("shovel", DATA_DIR + "/shovel.png");
  load_texture("sword", DATA_DIR + "/sword.png");
  load_texture("watering_can", DATA_DIR + "/assets/Misc/town.png");
  load_texture("bed", DATA_DIR + "/Single_Bed.png");
  load_texture("shirts",
               DATA_DIR + "/assets/Characters/StardewValley/shirts.png");
  load_texture("pants",
               DATA_DIR + "/assets/Characters/StardewValley/pants.png");
  load_texture("hats",
               DATA_DIR + "/assets/Characters/StardewValley/hats.png");
  load_texture(
      "hair", DATA_DIR + "/assets/Characters/StardewValley/hairstyles.png");
  load_texture("bodies",
               DATA_DIR + "/assets/Characters/StardewValley/bodies.png");
  load_texture("ground", DATA_DIR + "/assets/Farm/Environment/ground.png");
  load_texture("grass", DATA_DIR + "/grass.png");
  load_texture("cabin", DATA_DIR + "/cabin_final.png");
  load_texture("tree1", DATA_DIR + "/assets/Misc/tree2/tree1.png");
  load_texture("rock", DATA_DIR + "/assets/Misc/rock.png");
  load_texture(
      "portal",
      DATA_DIR + "/assets/Farm/Environment/Tilesets_Furniture.png");
  load_texture("menu_in_game", DATA_DIR + "/menu/woodTemplate.png");
  load_texture("exit", DATA_DIR + "/menu/salir.png");
  load_texture("btn_confirm_day", DATA_DIR + "/next_day_button.jpg");
  load_texture("enable", DATA_DIR + "/menu/enable_button.jpg");
  load_texture("empty", DATA_DIR + "/menu/empty_button.jpg");
  load_texture("btn_chat", DATA_DIR + "/assets/Misc/expression_chat.png");
  load_texture("clint", DATA_DIR + "/assets/Market/NPCs/NPC_Clint.png");
  load_texture("marnie", DATA_DIR + "/assets/Market/NPCs/NPC_Marnie.png");
  load_texture("pierre", DATA_DIR + "/assets/Market/NPCs/NPC_Pierre.png");
  load_texture("robin", DATA_DIR + "/assets/Market/NPCs/NPC_Robin.png");
  load_texture("crops", DATA_DIR + "/assets/Farm/Crops/Spring Crops.png");
  load_texture("chicken",
               DATA_DIR + "/assets/Farm/Animals/Baby Chicken Yellow.png");
  load_texture("cow_egg", DATA_DIR + "/assets/Farm/Animals/egg.png");
  load_texture("cow",
               DATA_DIR + "/assets/Farm/Animals/Female Cow Brown.png");
  load_texture("milk", DATA_DIR + "/assets/Farm/Animals/milk.png");
  load_texture(
      "furnitures",
      DATA_DIR + "/assets/Farm/Environment/Tilesets_Furniture.png");

  load_texture("barrel_water",
               DATA_DIR + "/assets/Misc/spr_deco_barrel_water.png");
  load_texture("barrel_swords",
               DATA_DIR + "/assets/Misc/spr_deco_barrel_swords.png");
  load_texture("barrel_closed",
               DATA_DIR + "/assets/Misc/spr_deco_barrel_closed.png");
  load_texture("well", DATA_DIR + "/assets/Misc/spr_deco_well.png");
  load_texture("crate_1", DATA_DIR + "/assets/Misc/spr_deco_crate_01.png");
  load_texture("crate_2", DATA_DIR + "/assets/Misc/spr_deco_crate_02.png");
  load_texture("beam", DATA_DIR + "/assets/Misc/spr_deco_beam.png");
  load_texture("community_center", DATA_DIR + "/assets/Market/Community "
                                   "Center/ComunityCenter_Offerings.png");

  load_texture("end_screen", DATA_DIR + "/end_screen.jpeg");
  load_texture("chest", DATA_DIR + "/assets/Caverns/items and trap_animation/chest/chest_4.png");
  load_texture("ore", DATA_DIR + "/assets/Caverns/Mining/ore.png");
  load_texture("end_screen", DATA_DIR + "/end_screen.jpeg");
  load_texture("chest", DATA_DIR + "/assets/Caverns/items and trap_animation/chest/chest_4.png");
  load_texture("ore", DATA_DIR + "/assets/Caverns/Mining/ore.png");

  //1. skeleton
  load_texture("skeleton_attack", 
              DATA_DIR + "/assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_attack.png");
  load_texture("skeleton_movement", 
              DATA_DIR + "/assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_movement.png");
  load_texture("skeleton_death", 
              DATA_DIR + "/assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_death.png");
  load_texture("skeleton_take_damage", 
              DATA_DIR + "/assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_take_damage.png");

  //2. vampire
  load_texture("vampire_attack", 
              DATA_DIR + "/assets/Caverns/Enemies/Vampire/enemies-vampire_attack.png");
  load_texture("vampire_death", 
              DATA_DIR + "/assets/Caverns/Enemies/Vampire/enemies-vampire_death.png");
  load_texture("vampire_movement", 
              DATA_DIR + "/assets/Caverns/Enemies/Vampire/enemies-vampire_movement.png");
  load_texture("vampire_take_damage", 
              DATA_DIR + "/assets/Caverns/Enemies/Vampire/enemies-vampire_take_damage.png");
  
  //3. orc
  load_texture("orc_attack", 
              DATA_DIR + "/assets/Caverns/Enemies/Orcs/Orc_Attack01.png");
  load_texture("orc_death", 
              DATA_DIR + "/assets/Caverns/Enemies/Orcs/Orc_Death.png");
  load_texture("orc_take_damage", 
              DATA_DIR + "/assets/Caverns/Enemies/Orcs/Orc_Hurt.png");
  load_texture("orc_movement", 
              DATA_DIR + "/assets/Caverns/Enemies/Orcs/Orc_Walk.png");

  //4. skull
  load_texture("skull_1", DATA_DIR + "/assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_1.png");
  load_texture("skull_2", DATA_DIR  + "/assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_2.png");
  load_texture("skull_3", DATA_DIR  + "/assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_3.png");
  load_texture("skull_4", DATA_DIR  + "/assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_4.png");
  load_texture("fire_skull", DATA_DIR  + "/assets/Caverns/Enemies/Skull/fire/fire_skull.png");


  load_texture("abandoned_chest", DATA_DIR + "/assets/Caverns/items and trap_animation/chest/chest_open_3.png");
  load_texture("trap_flame_down", DATA_DIR + "/assets/Caverns/items and trap_animation/flamethrower/flamethrower_1_2.png");
  load_texture("trap_flame_up", DATA_DIR + "/assets/Caverns/items and trap_animation/flamethrower/flamethrower_1_1.png");
  load_texture("trap_flame_right", DATA_DIR + "/assets/Caverns/items and trap_animation/flamethrower/flamethrower_2_2.png");
  load_texture("trap_spikes", DATA_DIR + "/assets/Caverns/items and trap_animation/peaks/peaks_1.png");
  load_texture("audio_buttons", DATA_DIR + "/button_sounds.jpeg");
    
}

void Loader::load_map_textures(SerializedWorld &world) {
  for (const SerializedZone &z : world.zones) {
    for (const SerializedVisualTile &v_tile : z.visual_tiles) {
      const std::string &path = v_tile.sheet;
      if (assets.count(path) == 0) {
        std::string relative_path = DATA_DIR + "/assets/";
        load_texture(path, relative_path + path);
      }
    }
  }
}
