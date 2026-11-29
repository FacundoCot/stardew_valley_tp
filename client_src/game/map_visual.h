#ifndef MAP_VISUAL_H
#define MAP_VISUAL_H

#include "../../common_src/world_serialization.h"
#include "../../common_src/zone.h"
#include "button.h"
#include "camera.h"
#include "loader.h"
#include "visual.h"
#include <SDL2pp/SDL2pp.hh>

class MapVisual {
private:
  // SDL2pp::Rect rect;
  Visual &visual;
  Loader &loader;
  SerializedWorld world;
  Camera &camera;

  Button btn_clint;
  Button btn_marnie;
  Button btn_pierre;
  Button btn_robin;

  const int TILE_SIZE = 16;

  static constexpr int NPC_X = 0;
  static constexpr int NPC_Y = 0;
  static constexpr int NPC_W = 16;
  static constexpr int NPC_H = 32;

  const SerializedZone &get_zone(ZoneId &kind);

  // house
  void draw_house(const SerializedZone &zone, Camera &camera);

  // farm
  void draw_zone(const SerializedZone &zone, Camera &camera);

  // village
  void draw_village(const SerializedZone &zone, Camera &camera);

public:
  explicit MapVisual(Visual &visual, Loader &loader, SerializedWorld &&world,
                     Camera &camera);
  void draw_map(ZoneId &zone, Camera &camera);
  MerchantType get_mouse_event(const SDL_Event &e);
};

#endif
