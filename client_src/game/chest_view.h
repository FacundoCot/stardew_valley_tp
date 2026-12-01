#ifndef CHEST_VIEW_H
#define CHEST_VIEW_H


#include "../../common_src/messages.h"
#include "inventory.h"
#include "loader.h"
#include "visual.h"
#include <SDL2/SDL.h>
#include <vector>

class ChestView {
private:
  Visual &visual;
  Loader &loader;
  Inventory &inventory;
  SDL2pp::Texture &texture_inventory;

  bool opened = false;
  std::vector<InventorySlot> slots;

  static constexpr int ROWS = 3;
  static constexpr int COLS = 10;
  static constexpr int TOTAL_SLOTS = ROWS * COLS;

  int x_inv_slot = 0;
  int y_inv_slot = 64;
  int w_inv_slot = 15;
  int h_inv_slot = 15;
  int scale = 3;
  int padding = 10;

  std::pair<int, int> get_grid_origin() const;

public:
  ChestView(Visual &visual, Loader &loader, Inventory &inventory);

  void update_from_server(const ServerMessage &response);
  void draw();
  bool is_open() const;
  void close();
  ClientMessage handle_event(const SDL_Event &e);
};

#endif

