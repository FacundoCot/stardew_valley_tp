#include "gift_receiver.h"

GiftReceiver::GiftReceiver(Visual &visual, Loader &loader, Inventory &inventory)
    : visual(visual), loader(loader), inventory(inventory),
      accept_btn(loader.get_texture("community_center"),
                 SDL2pp::Rect(0, 0, 0, 0), BTN_SRC),
      reject_btn(loader.get_texture("community_center"),
                 SDL2pp::Rect(0, 0, 0, 0), BTN_SRC) {}

void GiftReceiver::update(const ServerMessage &response) {
  pending_gift = response.pending_gift;
}

bool GiftReceiver::has_pending_gift() const {
  return pending_gift.has_value();
}

void GiftReceiver::draw() {
  if (!pending_gift.has_value()) {
    return;
  }

  SDL2pp::Renderer &renderer = visual.get_renderer();
  int screen_w = visual.get_window().GetWidth();
  int screen_h = visual.get_window().GetHeight();

  int box_w = 340;
  int box_h = 160;
  int box_x = (screen_w - box_w) / 2;
  int box_y = (screen_h - box_h) / 2;

  renderer.SetDrawColor(245, 222, 179, 255);
  renderer.FillRect(SDL2pp::Rect(box_x, box_y, box_w, box_h));
  renderer.SetDrawColor(72, 43, 25, 255);
  renderer.DrawRect(SDL2pp::Rect(box_x, box_y, box_w, box_h));


  std::string msg_text = pending_gift->sender + " te ofrece un regalo";
  CachedText &title = visual.get_cached_text("gift_title", msg_text, 72, 43, 25);
  visual.draw_text_cached("gift_title", msg_text,
                          box_x + (box_w - title.width) / 2, box_y + 14,
                          72, 43, 25);


  int icon_size = 36;
  inventory.draw_item(visual, loader, pending_gift->type, pending_gift->quality,
                      box_x + (box_w - icon_size) / 2, box_y + 46,
                      icon_size, icon_size);


  int btn_w = 120;
  int btn_h = 40;
  int btn_y = box_y + box_h - btn_h - 16;
  int accept_x = box_x + 30;
  int reject_x = box_x + box_w - btn_w - 30;

  accept_btn.set_rect(accept_x, btn_y, btn_w, btn_h);
  reject_btn.set_rect(reject_x, btn_y, btn_w, btn_h);

  accept_btn.draw(visual);
  reject_btn.draw(visual);
  loader.get_texture("community_center").SetColorMod(255, 255, 255);

  CachedText &acc_txt =
      visual.get_cached_text("gift_accept", "Aceptar", 47, 112, 48);
  visual.draw_text_cached("gift_accept", "Aceptar",
                          accept_x + (btn_w - acc_txt.width) / 2,
                          btn_y + (btn_h - acc_txt.height) / 2, 47, 112, 48);

  CachedText &rej_txt =
      visual.get_cached_text("gift_reject", "Rechazar", 160, 40, 40);
  visual.draw_text_cached("gift_reject", "Rechazar",
                          reject_x + (btn_w - rej_txt.width) / 2,
                          btn_y + (btn_h - rej_txt.height) / 2, 160, 40, 40);
}

ClientMessage GiftReceiver::handle_event(const SDL_Event &e) {
  ClientMessage msg;
  msg.type = ActionType::NULL_ACTION;

  if (!pending_gift.has_value()) {
    return msg;
  }

  if (e.type == SDL_MOUSEMOTION) {
    accept_btn.update_is_hovered(e.motion.x, e.motion.y);
    reject_btn.update_is_hovered(e.motion.x, e.motion.y);
    return msg;
  }

  if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE &&
      e.key.repeat == 0) {
    msg.type = ActionType::RESPOND_GIFT;
    msg.gift_id = pending_gift->id;
    msg.accepted = false;
    pending_gift.reset();
    return msg;
  }

  if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_RIGHT) {
    int mx = e.button.x;
    int my = e.button.y;

    if (accept_btn.is_clicked(mx, my)) {
      msg.type = ActionType::RESPOND_GIFT;
      msg.gift_id = pending_gift->id;
      msg.accepted = true;
      pending_gift.reset();
      return msg;
    }

    if (reject_btn.is_clicked(mx, my)) {
      msg.type = ActionType::RESPOND_GIFT;
      msg.gift_id = pending_gift->id;
      msg.accepted = false;
      pending_gift.reset();
      return msg;
    }
  }

  return msg;
}
