#ifndef CAMERA_H
#define CAMERA_H

#include "visual.h"
#include <SDL2pp/Rect.hh>
#include "../../common_src/messages.h"

class Camera {
private:
  SDL2pp::Rect view;
  int width_map, height_map;

  float zoom = 2.0f;
  int screen_w = 800;
  int screen_h = 600;



public:
  Camera();

  void update_pos(PlayerState& player, int player_w, int player_h);
  void set_dimensions(int width, int height);
  void set_dimensions_map(int& width, int& height);
  void set_zoom(float new_zoom);
  float get_zoom() const;
  SDL2pp::Rect &get_rect();
};

#endif
