#ifndef BUTTON_H
#define BUTTON_H

#include "loader.h"
#include "visual.h"
#include <SDL2pp/Optional.hh>
#include <SDL2pp/Rect.hh>

class Button {
private:
  SDL2pp::Texture *texture;
  SDL2pp::Rect button;
  SDL2pp::Optional<SDL2pp::Rect> src;
  bool is_hovered = false;

public:
  Button(SDL2pp::Texture &texture, int x, int y, int w, int h);
  Button(SDL2pp::Texture &texture_rcv, const SDL2pp::Rect &dest,
         const SDL2pp::Rect &src);

  void draw(Visual &visual) const;
  bool is_clicked(int &mouse_x, int &mouse_y) const;
  void update_is_hovered(int mouse_x, int mouse_y);
  void set_rect(int x, int y, int w, int h);
};

#endif
