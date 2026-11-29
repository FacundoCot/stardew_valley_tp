#include "map_visual.h"
#include "../../common_src/define.h"
#include "../../common_src/world_serialization.h"
#include "../../common_src/zone.h"
#include "camera.h"
#include "loader.h"
#include "visual.h"

#include <SDL2pp/SDL2pp.hh>

MapVisual::MapVisual(Visual &visual, Loader &loader, SerializedWorld &&world,
                     Camera &camera)
    : visual(visual), loader(loader), world(std::move(world)), camera(camera),
      btn_clint(loader.get_texture("clint"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_marnie(loader.get_texture("marnie"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                 SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_pierre(loader.get_texture("pierre"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                 SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)),
      btn_robin(loader.get_texture("robin"), SDL2pp::Rect(0, 0, NPC_W, NPC_H),
                SDL2pp::Rect(NPC_X, NPC_Y, NPC_W, NPC_H)) {}

void MapVisual::draw_map(ZoneId &zone, Camera &camera) {
  const SerializedZone &zone_ser = get_zone(zone);
  switch (zone.kind) {
  case ZoneId::Kind::FARM:
  case ZoneId::Kind::CAVE_LEVEL:
  case ZoneId::Kind::COMMUNITY_CENTER:
    draw_zone(zone_ser, camera);
    break;
  case ZoneId::Kind::HOUSE:
    draw_house(zone_ser, camera);
    break;
  case ZoneId::Kind::VILLAGE:
    draw_village(zone_ser, camera);
    break;
  }

  return;
}

void MapVisual::draw_zone(const SerializedZone &zone, Camera &camera) {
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

void MapVisual::draw_house(const SerializedZone &zone, Camera &camera) {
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
    
    std::cout << "beds size : " + std::to_string(zone.beds.size()) << "\n";
    for(const auto& b: zone.beds) {
        SDL2pp::Texture& bed_tex = loader.get_texture("bed");
        int x = b.first;
        int y = b.second;

        int dest_w = bed_tex.GetWidth();
        int dest_h = bed_tex.GetHeight();

        int dest_x = static_cast<int>(x)*TILE_SIZE - camera.get_rect().x - dest_w;
        int dest_y = static_cast<int>(y)*TILE_SIZE - camera.get_rect().y - dest_h;

        SDL2pp::Rect dest_bed(dest_x, dest_y, dest_w, dest_h);
        SDL2pp::Rect src_bed(0,0, 64, 128);
        visual.get_renderer().Copy(bed_tex, src_bed, src_bed);
        
    }
    visual.get_renderer().Copy(txt, src, dest);
  }
}

void MapVisual::draw_village(const SerializedZone &zone, Camera &camera) {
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
    if (z.id.kind == kind.kind) {
      return z;
    }
  }
  throw std::runtime_error(
      "Error at MapVisual. There is no coincidence with id received");
}

MerchantType MapVisual::get_mouse_event(const SDL_Event &e) {
  float z = camera.get_zoom();

  if (e.type == SDL_MOUSEMOTION) {
    int mx = static_cast<int>(e.motion.x / z);
    int my = static_cast<int>(e.motion.y / z);

    btn_clint.update_is_hovered(mx, my);
    btn_marnie.update_is_hovered(mx, my);
    btn_pierre.update_is_hovered(mx, my);
    btn_robin.update_is_hovered(mx, my);

  } else if (e.type == SDL_MOUSEBUTTONDOWN &&
             e.button.button == SDL_BUTTON_LEFT) {
    int mx = static_cast<int>(e.button.x / z);
    int my = static_cast<int>(e.button.y / z);

    if (btn_clint.is_clicked(mx, my)) {
      return MerchantType::CLINT;
    }
    if (btn_marnie.is_clicked(mx, my)) {
      return MerchantType::MARNIE;
    }
    if (btn_pierre.is_clicked(mx, my)) {
      return MerchantType::PIERRE;
    }
    if (btn_robin.is_clicked(mx, my)) {
      return MerchantType::ROBIN;
    }
  }
  return MerchantType::NONE;
}
