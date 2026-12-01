#ifndef GIFT_RECEIVER_H
#define GIFT_RECEIVER_H


#include "../../common_src/messages.h"
#include "button.h"
#include "inventory.h"
#include "loader.h"
#include "visual.h"
#include <SDL2/SDL.h>
#include <optional>

class GiftReceiver {
private:
  Visual &visual;
  Loader &loader;
  Inventory &inventory;

  std::optional<GiftState> pending_gift;
  Button accept_btn;
  Button reject_btn;

  static constexpr SDL2pp::Rect BTN_SRC{503, 108, 99, 48};

public:
  GiftReceiver(Visual &visual, Loader &loader, Inventory &inventory);

  void update(const ServerMessage &response);
  void draw();
  bool has_pending_gift() const;
  ClientMessage handle_event(const SDL_Event &e);
};

#endif





