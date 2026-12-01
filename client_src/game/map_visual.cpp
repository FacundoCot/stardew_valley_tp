#include "map_visual.h"
#include "../../common_src/define.h"
#include "../../common_src/world_serialization.h"
#include "../../common_src/zone.h"
#include "camera.h"
#include "community_center_view.h"
#include "loader.h"
#include "visual.h"

#include <SDL2pp/SDL2pp.hh>
#include <algorithm>
#include <string>

MapVisual::MapVisual(Visual &visual, Loader &loader, SerializedWorld &&world,
                     Camera &camera, AudioManager& audio)
    : visual(visual), loader(loader), world(std::move(world)), camera(camera), audio(audio),
      btn_clint(loader.get_texture("clint"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_marnie(loader.get_texture("marnie"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                 SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_pierre(loader.get_texture("pierre"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                 SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_robin(loader.get_texture("robin"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      community_center(visual, loader, audio) {}

void MapVisual::draw_map(ZoneId &zone) {
  const SerializedZone &zone_ser = get_zone(zone);
  switch (zone.kind) {
  case ZoneId::Kind::FARM:
    draw_farm(zone_ser);
    break;
  case ZoneId::Kind::CAVE_LEVEL:
    draw_cave_level(zone_ser);
    break;
  case ZoneId::Kind::COMMUNITY_CENTER:
    draw_community_center(zone_ser);
    break;
  case ZoneId::Kind::HOUSE:
    draw_house(zone_ser);
    break;
  case ZoneId::Kind::VILLAGE:
    draw_village(zone_ser);
    break;
  }

  return;
}

void MapVisual::draw_cave_level(const SerializedZone &zone) {
  for (const SerializedVisualTile &tile : zone.visual_tiles) {
    
    int dest_x = tile.x * TILE_SIZE - camera.get_rect().x;
    int dest_y = tile.y * TILE_SIZE - camera.get_rect().y;

    if (dest_x + TILE_SIZE < 0 || dest_x + TILE_SIZE > camera.get_rect().w ||
        dest_y + TILE_SIZE < 0 || dest_y + TILE_SIZE > camera.get_rect().h) {
      continue;
    }

    SDL2pp::Texture &txt = loader.get_texture(tile.sheet);
    SDL2pp::Rect src(tile.col * TILE_SIZE, tile.row * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE);
    SDL2pp::Rect dest(dest_x, dest_y, TILE_SIZE, TILE_SIZE);

    visual.get_renderer().Copy(txt, src, dest);
  }

  for (auto& element : zone.static_elements) {
    const bool is_ore = 
        (element.type == StaticElementType::ORE_COAL ||
        element.type == StaticElementType::ORE_GOLD ||
        element.type == StaticElementType::ORE_SILVER ||
        element.type == StaticElementType::ORE_LAPIS);

    if ( !is_ore &&
        element.type != StaticElementType::ABANDONED_CHEST && 
        element.type != StaticElementType::TRAP_FLAME_DOWN &&
        element.type != StaticElementType::TRAP_FLAME_LEFT &&
        element.type != StaticElementType::TRAP_FLAME_RIGHT &&
        element.type != StaticElementType::TRAP_FLAME_UP &&
        element.type != StaticElementType::TRAP_SPIKES) {
          continue;
    }
    if (is_ore && is_ore_depleted(element.cell.first, element.cell.second)) {
      continue;
    }

    auto item = get_item_rect(element.type);
    
    int dest_x = element.cell.first * TILE_SIZE - camera.get_rect().x;
    int dest_y = element.cell.second * TILE_SIZE - camera.get_rect().y;

    int dest_w = item.first.has_value() ? item.first->w : item.second.GetWidth();
    int dest_h = item.first.has_value() ? item.first->h : item.second.GetHeight();

    SDL_RendererFlip flip= SDL_FLIP_NONE; 

    if (element.type == StaticElementType::TRAP_FLAME_LEFT) {
      flip = SDL_FLIP_HORIZONTAL;
      dest_x -= (dest_w - TILE_SIZE);
    }else if (element.type == StaticElementType::TRAP_FLAME_UP) {
      flip = SDL_FLIP_VERTICAL;
      dest_y -= (dest_h - TILE_SIZE);
    }



    visual.get_renderer().Copy(item.second, item.first, 
                               SDL2pp::Rect(dest_x, dest_y, dest_w, dest_h), 
                               0.0, SDL2pp::NullOpt, flip);

  }
}

bool MapVisual::is_ore_depleted(const int& x, const int& y) {
  for (const auto& ore: depleted_ores) {
    if (ore.cell_x == x && ore.cell_y == y) {
      return true;
    }
  }
  return false;
}

std::pair<std::optional<SDL2pp::Rect>, SDL2pp::Texture&> MapVisual::get_item_rect(const StaticElementType& type) {
  switch (type)
  {
  case StaticElementType::ABANDONED_CHEST:
    return {SDL2pp::NullOpt, loader.get_texture("abandoned_chest")};
  case StaticElementType::ORE_COAL:
    return {SDL2pp::Rect(4, 33, 25, 26), loader.get_texture("ore")};
  case StaticElementType::ORE_GOLD:
    return {SDL2pp::Rect(4, 97, 26, 26), loader.get_texture("ore")};
  case StaticElementType::ORE_LAPIS:
    return {SDL2pp::Rect(5, 65, 25, 25), loader.get_texture("ore")};
  case StaticElementType::ORE_SILVER:
    return {SDL2pp::Rect(2,2, 27, 23), loader.get_texture("ore")};
  case StaticElementType::TRAP_FLAME_DOWN:
  case StaticElementType::TRAP_FLAME_UP:
    return {SDL2pp::NullOpt, loader.get_texture("trap_flame_down")};
  case StaticElementType::TRAP_FLAME_RIGHT:
  case StaticElementType::TRAP_FLAME_LEFT:
    return {SDL2pp::NullOpt, loader.get_texture("trap_flame_right")};

  case StaticElementType::TRAP_SPIKES:
    return {SDL2pp::NullOpt, loader.get_texture("trap_spikes")};

  
  default:
    throw std::runtime_error("error at MapVisual, there is no StaticElementType with code: " + 
                              std::to_string(static_cast<uint8_t>(type)));
  }
}


void MapVisual::draw_community_center(const SerializedZone &zone) {
  for (const SerializedVisualTile &tile : zone.visual_tiles) {
    int dest_x = tile.x * TILE_SIZE - camera.get_rect().x;
    int dest_y = tile.y * TILE_SIZE - camera.get_rect().y;

    if (dest_x + TILE_SIZE < 0 || dest_x + TILE_SIZE > camera.get_rect().w ||
        dest_y + TILE_SIZE < 0 || dest_y + TILE_SIZE > camera.get_rect().h) {
      continue;
    }

    SDL2pp::Texture &txt = loader.get_texture(tile.sheet);
    SDL2pp::Rect src(tile.col * TILE_SIZE, tile.row * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE);
    SDL2pp::Rect dest(dest_x, dest_y, TILE_SIZE, TILE_SIZE);

    visual.get_renderer().Copy(txt, src, dest);
  }
}

void MapVisual::draw_farm(const SerializedZone &zone) {
  for (const SerializedVisualTile &tile : zone.visual_tiles) {
    int dest_x = tile.x * TILE_SIZE - camera.get_rect().x;
    int dest_y = tile.y * TILE_SIZE - camera.get_rect().y;

    if (dest_x + TILE_SIZE < 0 || dest_x + TILE_SIZE > camera.get_rect().w ||
        dest_y + TILE_SIZE < 0 || dest_y + TILE_SIZE > camera.get_rect().h) {
      continue;
    }

    SDL2pp::Texture &txt = loader.get_texture(tile.sheet);
    SDL2pp::Rect src(tile.col * TILE_SIZE, tile.row * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE);
    SDL2pp::Rect dest(dest_x, dest_y, TILE_SIZE, TILE_SIZE);

    visual.get_renderer().Copy(txt, src, dest);
  }
  draw_crops();
  draw_animals();
  draw_decoration();
}

void MapVisual::draw_crops() {
  SDL2pp::Texture &tex = loader.get_texture("crops");
  for (const FarmPlotState &plot : plots) {
    int cell_screen_x = plot.cell_x * TILE_SIZE - camera.get_rect().x;
    int cell_screen_y = plot.cell_y * TILE_SIZE - camera.get_rect().y;

    if (!plot.has_crop) {
      continue;
    }

    auto it = crops.find({plot.crop_type, plot.ready_to_harvest});
    if (it == crops.end()) {
      continue;
    }

    const SDL2pp::Rect &src = it->second;

    int dest_x = cell_screen_x + (TILE_SIZE - src.w) / 2;
    int dest_y = cell_screen_y + (TILE_SIZE - src.h) / 2;

    visual.get_renderer().Copy(tex, src,
                               SDL2pp::Rect(dest_x, dest_y, src.w, src.h));

    if (plot.needs_water) {
      SDL2pp::Texture &water_warning = loader.get_texture("watering_can");

      visual.get_renderer().Copy(
          water_warning, SDL2pp::Rect(673, 705, 12, 14),
          SDL2pp::Rect(dest_x, dest_y - 10, src.w, src.h));
    }
    if (plot.ready_to_harvest) {
      auto it = deco.find(plot.crop_type);
      if (it == deco.end()) {
        continue;
      }

      int dest_w_place_h, dest_h_place_h;
      if (it->second.has_value()) {
        dest_w_place_h = it->second->w;
        dest_h_place_h = it->second->h;
      } else {
        throw std::runtime_error("Errro at MapVisual. No such crop");
      }

      visual.get_renderer().Copy(
          tex, it->second,
          SDL2pp::Rect(dest_x, dest_y - 20, dest_w_place_h, dest_h_place_h));
    }
  }
  return;
}

void MapVisual::draw_animals() {
  for (const AnimalState &a : animals) {
    bool is_cow = (a.type == AnimalType::COW) ? true : false;

    SDL2pp::Rect src;
    SDL2pp::Texture &tex = (a.type == AnimalType::CHICKEN)
                               ? loader.get_texture("chicken")
                               : loader.get_texture("cow");

    int dest_w, dest_h;

    int dest_x = a.cell_x * TILE_SIZE - camera.get_rect().x;
    int dest_y = a.cell_y * TILE_SIZE - camera.get_rect().y;

    if (is_cow) {
      src = SDL2pp::Rect(COW_X, COW_Y, COW_W, COW_H);
      dest_w = COW_W;
      dest_h = COW_H;
      if (a.has_product) {
        SDL2pp::Texture &milk = loader.get_texture("milk");

        visual.get_renderer().Copy(
            milk, SDL2pp::Rect(0, 0, milk.GetWidth(), milk.GetHeight()),
            SDL2pp::Rect(dest_x, dest_y - milk.GetHeight(), milk.GetWidth(),
                         milk.GetHeight()));
      }

    } else {
      src = SDL2pp::Rect(CHICKEN_X, CHICKEN_Y, CHICKEN_w, CHICKEN_H);
      dest_w = CHICKEN_w;
      dest_h = CHICKEN_H;
      if (a.has_product) {
        SDL2pp::Texture &egg = loader.get_texture("chicken");

        visual.get_renderer().Copy(egg, SDL2pp::Rect(4, 38, 9, 9),
                                   SDL2pp::Rect(dest_x + 10, dest_y + 9, 9, 9));
      }
    }

    SDL2pp::Rect dest(dest_x, dest_y, dest_w, dest_h);
    visual.get_renderer().Copy(tex, src, dest);
  }
}

void MapVisual::draw_decoration() {
  for (const PlacedObjectState &object : objects_placed) {
    SDL2pp::Texture &tex = get_deco_tex(object.type);

    auto it = deco.find(object.type);
    if (it == deco.end()) {
      continue;
    }

    int dest_x = object.cell_x * TILE_SIZE - camera.get_rect().x;
    int dest_y = object.cell_y * TILE_SIZE - camera.get_rect().y;

    int dest_w = it->second.has_value() ? it->second->w : tex.GetWidth();
    int dest_h = it->second.has_value() ? it->second->h : tex.GetHeight();

    SDL2pp::Rect dest(dest_x, dest_y, dest_w, dest_h);

    visual.get_renderer().Copy(tex, it->second, dest);
  }
}

SDL2pp::Texture &MapVisual::get_deco_tex(const ItemType &type) {
  switch (type) {
  case ItemType::CHAIR:
  case ItemType::FLOWERS_1:
  case ItemType::FLOWERS_2:
  case ItemType::STATUE:
  case ItemType::POTTED_PLANT:
  case ItemType::ARMCHAIR:
    return loader.get_texture("furnitures");

  case ItemType::BEAM:
    return loader.get_texture("beam");
  case ItemType::BARREL_CLOSED:
    return loader.get_texture("barrel_closed");
  case ItemType::BARREL_SWORDS:
    return loader.get_texture("barrel_swords");
  case ItemType::BARREL_WATER:
    return loader.get_texture("barrel_water");
  case ItemType::CRATE_1:
    return loader.get_texture("crate_1");
  case ItemType::CRATE_2:
    return loader.get_texture("crate_2");
  case ItemType::WELL:
    return loader.get_texture("well");
  case ItemType::CHEST:
    return loader.get_texture("chest");
    

  default:
    throw std::runtime_error(
        "Error at MapVisual. there is no item type with code: " +
        std::to_string(static_cast<uint8_t>(type)));
  }
}

void MapVisual::draw_house(const SerializedZone &zone) {
  for (const SerializedVisualTile &tile : zone.visual_tiles) {
    int dest_x = tile.x * TILE_SIZE - camera.get_rect().x;
    int dest_y = tile.y * TILE_SIZE - camera.get_rect().y;

    if (dest_x + TILE_SIZE < 0 || dest_x + TILE_SIZE > camera.get_rect().w ||
        dest_y + TILE_SIZE < 0 || dest_y + TILE_SIZE > camera.get_rect().h) {
      continue;
    }
    SDL2pp::Texture &txt = loader.get_texture(tile.sheet);
    SDL2pp::Rect src(tile.col * TILE_SIZE, tile.row * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE);
    SDL2pp::Rect dest(dest_x, dest_y, TILE_SIZE, TILE_SIZE);

    visual.get_renderer().Copy(txt, src, dest);
  }

  for (const auto &element : zone.static_elements) {
    if (element.type != StaticElementType::BED) {
      continue;
    }
    SDL2pp::Texture &bed_tex = loader.get_texture("bed");

    float scale_bed = 0.5f;
    int dest_w = bed_tex.GetWidth() * scale_bed;
    int dest_h = bed_tex.GetHeight() * scale_bed;

    int dest_x =
        (element.cell.first + 1) * TILE_SIZE - camera.get_rect().x - dest_w;
    int dest_y = (element.cell.second + 1) * TILE_SIZE - camera.get_rect().y -
                 dest_h / 2;

    SDL2pp::Rect dest_bed(dest_x, dest_y, dest_w, dest_h);
    SDL2pp::Rect src_bed(0, 0, 64, 128);
    visual.get_renderer().Copy(bed_tex, src_bed, dest_bed);
  }
  draw_decoration();
}

void MapVisual::draw_village(const SerializedZone &zone) {
  for (const SerializedVisualTile &tile : zone.visual_tiles) {
    int dest_x = tile.x * TILE_SIZE - camera.get_rect().x;
    int dest_y = tile.y * TILE_SIZE - camera.get_rect().y;

    if (dest_x + TILE_SIZE < 0 || dest_x + TILE_SIZE > camera.get_rect().w ||
        dest_y + TILE_SIZE < 0 || dest_y + TILE_SIZE > camera.get_rect().h) {
      continue;
    }
    SDL2pp::Texture &txt = loader.get_texture(tile.sheet);
    SDL2pp::Rect src(tile.col * TILE_SIZE, tile.row * TILE_SIZE, TILE_SIZE,
                     TILE_SIZE);
    SDL2pp::Rect dest(dest_x, dest_y, TILE_SIZE, TILE_SIZE);

    visual.get_renderer().Copy(txt, src, dest);
  }

  for (const MerchantPosition &npc_pos : zone.merchants) {
    int dest_x = static_cast<int>(npc_pos.x) * TILE_SIZE - camera.get_rect().x;
    int dest_y = static_cast<int>(npc_pos.y) * TILE_SIZE - camera.get_rect().y -
                 NPC_H / 2;

    switch (npc_pos.type) {
    case MerchantType::CLINT:
      btn_clint.set_rect(dest_x, dest_y, NPC_W, NPC_H);
      break;
    case MerchantType::MARNIE:
      btn_marnie.set_rect(dest_x, dest_y, NPC_W, NPC_H);
      break;
    case MerchantType::PIERRE:
      btn_pierre.set_rect(dest_x, dest_y, NPC_W, NPC_H);
      break;
    case MerchantType::ROBIN:
      btn_robin.set_rect(dest_x, dest_y, NPC_W, NPC_H);
      break;
    default:
      break;
    }
  }

  btn_clint.draw(visual);
  btn_marnie.draw(visual);
  btn_pierre.draw(visual);
  btn_robin.draw(visual);
}

const SerializedZone &MapVisual::get_zone(ZoneId &kind) {
  for (const auto &z : world.zones) {
    if (z.id == kind) {
      return z;
    }
  }
  throw std::runtime_error(
      "Error at MapVisual. There is no coincidence with id received");
}

std::optional<std::pair<uint16_t, uint16_t>>
MapVisual::get_mouse_event(const SDL_Event &e) {
  if (e.type != SDL_MOUSEBUTTONDOWN || e.button.button != SDL_BUTTON_LEFT) {
    return std::nullopt;
  }
  float z = camera.get_zoom();

  int world_x = static_cast<int>(e.button.x / z) + camera.get_rect().x;
  int world_y = static_cast<int>(e.button.y / z) + camera.get_rect().y;

  if (world_x < 0 || world_y < 0) {
    return std::nullopt;
  }

  uint16_t cell_x = static_cast<uint16_t>(world_x / TILE_SIZE);
  uint16_t cell_y = static_cast<uint16_t>(world_y / TILE_SIZE);

  return std::make_pair(cell_x, cell_y);
}

void MapVisual::update(const ServerMessage &response) {
  if (response.placed_objects.size() > objects_placed.size()) {
    audio.play_sfx("place_element");
  }

  if (response.farm_plots.size() > plots.size()) {
    audio.play_sfx("plant"); // arar tierra
  }

  for (size_t i = 0; i < plots.size(); ++i) {
    if (plots[i].has_crop != response.farm_plots[i].has_crop) {
      audio.play_sfx("plant");
    } else if (plots[i].needs_water && !response.farm_plots[i].needs_water) {
      audio.play_sfx("water_plants");
    }
  }

  if (animals.size() == response.animals.size()) {
    for (size_t i = 0; i < animals.size(); ++i) {
      if (animals[i].has_product && !response.animals[i].has_product) {
        audio.play_sfx("pick_egg_milk");
      }
    }
  }


  animals = response.animals;
  plots = response.farm_plots;
  objects_placed = response.placed_objects;
  depleted_ores = response.depleted_ores;
  community_center.update(response);
}

void MapVisual::draw_bundle_interface() { community_center.draw(); }

bool MapVisual::has_open_bundle() const { return community_center.is_open(); }

void MapVisual::close_bundle() { community_center.close(); }

bool MapVisual::handle_bundle_mouse_event(const SDL_Event &e) {
  return community_center.handle_mouse_event(e);
}

uint8_t MapVisual::get_selected_slot() const {
  return community_center.get_selected_slot();
}

bool MapVisual::is_money_bundle() const {
  return community_center.is_money_bundle();
}

uint32_t MapVisual::get_player_coins() const {
  return community_center.get_player_coins();
}