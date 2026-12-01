#include "chest_view.h"

#include "chest_view.h"

ChestView::ChestView(Visual &visual, Loader &loader, Inventory &inventory)
    : visual(visual), loader(loader), inventory(inventory),
      texture_inventory(loader.get_texture("Inventory")), slots(TOTAL_SLOTS) {}

std::pair<int, int> ChestView::get_grid_origin() const {
  int dest_w = w_inv_slot * scale;
  int dest_h = h_inv_slot * scale;
  int total_w = dest_w * COLS;
  int total_h = dest_h * ROWS;

  int start_x = (visual.get_window().GetWidth() - total_w) / 2;
  // Un poco arriba del centro para dejar aire sobre la barra del inventario
  int start_y = (visual.get_window().GetHeight() - total_h) / 2 - 40;
  return {start_x, start_y};
}

void ChestView::update_from_server(const ServerMessage &response) {
  if (!response.open_chest.has_value()) {
    opened = false;
    return;
  }

  opened = true;
  for (auto &slot : slots) {
    slot.is_empty = true;
  }

  for (const auto &server_slot : response.open_chest->slot_vector) {
    uint8_t i = server_slot.index;
    if (i < slots.size()) {
      slots[i].type = server_slot.type;
      slots[i].quality = server_slot.quality;
      slots[i].quantity = server_slot.quantity;
      slots[i].is_empty = false;
    }
  }
}

void ChestView::draw() {
  if (!opened) {
    return;
  }

  visual.draw_black_overlay();

  int dest_w = w_inv_slot * scale;
  int dest_h = h_inv_slot * scale;
  auto [start_x, start_y] = get_grid_origin();

  for (int row = 0; row < ROWS; ++row) {
    for (int col = 0; col < COLS; ++col) {
      int idx = row * COLS + col;
      int dest_x = start_x + col * dest_w;
      int dest_y = start_y + row * dest_h;

      visual.draw(texture_inventory, x_inv_slot, y_inv_slot, h_inv_slot,
                  w_inv_slot, dest_x, dest_y, dest_h, dest_w);

      if (!slots[idx].is_empty) {
        inventory.draw_item(visual, loader, slots[idx].type, slots[idx].quality,
                            dest_x + padding, dest_y + padding,
                            dest_w - padding * 2, dest_h - padding * 2);
      }
    }
  }
}

bool ChestView::is_open() const { return opened; }

void ChestView::close() { opened = false; }

ClientMessage ChestView::handle_event(const SDL_Event &e) {
  ClientMessage msg;
  msg.type = ActionType::NULL_ACTION;

  if (!opened) {
    return msg;
  }

  if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE &&
      e.key.repeat == 0) {
    close();
    msg.type = ActionType::CLOSE_CHEST;
    return msg;
  }

  if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
    int mx = e.button.x;
    int my = e.button.y;

    int dest_w = w_inv_slot * scale;
    int dest_h = h_inv_slot * scale;
    auto [start_x, start_y] = get_grid_origin();

    // 1. Clic dentro de la grilla 3x10 del cofre -> retirar ítem
    if (mx >= start_x && mx < start_x + dest_w * COLS &&
        my >= start_y && my < start_y + dest_h * ROWS) {
      int col = (mx - start_x) / dest_w;
      int row = (my - start_y) / dest_h;
      int idx = row * COLS + col;

      if (!slots[idx].is_empty) {
        msg.type = ActionType::WITHDRAW_ITEM;
        msg.slot_index = static_cast<uint8_t>(idx);
        msg.remove_mode = RemoveMode::ONE;
      }
      return msg;
    }

    // 2. Clic en un slot del inventario abajo -> depositar ítem
    auto inv_slot = inventory.get_slot(visual, mx, my);
    if (inv_slot.has_value()) {
      msg.type = ActionType::DEPOSIT_ITEM;
      msg.slot_index = *inv_slot;
      msg.remove_mode = RemoveMode::ONE;
      return msg;
    }
  }

  return msg;
}