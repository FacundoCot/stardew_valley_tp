#include "community_center_view.h"

#include <algorithm>

CommunityCenterView::CommunityCenterView(Visual &visual, Loader &loader, AudioManager& audio)
    : visual(visual), loader(loader), audio(audio),
      donate_btn(loader.get_texture("community_center"),
                 SDL2pp::Rect(0, 0, 0, 0), DONATE_BTN_SRC) {}

void CommunityCenterView::draw_bundle_item_icon(ItemType type, int x, int y,
                                                int w, int h) {
  auto it = bundle_item_sprites.find(type);
  if (it == bundle_item_sprites.end()) {
    return;
  }

  SDL2pp::Texture &texture = loader.get_texture(it->second.sheet);
  visual.get_renderer().Copy(texture, it->second.src, SDL2pp::Rect(x, y, w, h));
}

std::string CommunityCenterView::get_bundle_item_name(ItemType type) const {
  switch (type) {
  case ItemType::STRAWBERRY:
    return "Frutilla";
  case ItemType::ONION:
    return "Cebolla";
  case ItemType::POTATO:
    return "Papa";
  case ItemType::PUMPKIN:
    return "Calabaza";
  case ItemType::COAL:
    return "Carbon";
  case ItemType::LAPIS_LAZULI:
    return "Lapislazuli";
  case ItemType::SILVER:
    return "Plata";
  case ItemType::GOLD:
    return "Oro";
  case ItemType::MILK:
    return "Leche";
  case ItemType::EGG:
    return "Huevo";
  default:
    return "Objeto";
  }
}

std::string CommunityCenterView::get_bundle_title(BundleType type) const {
  switch (type) {
  case BundleType::CROPS:
    return "Cultivos";
  case BundleType::METALS:
    return "Minerales";
  case BundleType::ANIMALS:
    return "Animales";
  case BundleType::FIGHT:
    return "Combate";
  case BundleType::MONEY:
    return "Dinero";
  }
  return "";
}

void CommunityCenterView::draw_bundle_text(const BundleLayout &layout,
                                           const std::string &id,
                                           const std::string &text,
                                           int source_x, int source_y,
                                           RGB color) {
  int x = layout.panel_x + static_cast<int>(source_x * layout.scale);
  int y = layout.panel_y + static_cast<int>(source_y * layout.scale);
  visual.draw_text_cached(id, text, x, y, color.r, color.g, color.b);
}

void CommunityCenterView::draw_progress_bar(int x, int y, int w, int h,
                                            int padding, int donated,
                                            int required) {
  SDL2pp::Renderer &renderer = visual.get_renderer();
  const float progress = required > 0
                             ? std::clamp(static_cast<float>(donated) /
                                              static_cast<float>(required),
                                          0.0f, 1.0f)
                             : 0.0f;

  renderer.SetDrawColor(BUNDLE_TEXT_COLOR.r, BUNDLE_TEXT_COLOR.g,
                        BUNDLE_TEXT_COLOR.b, 255);
  renderer.DrawRect(SDL2pp::Rect(x, y, w, h));

  renderer.SetDrawColor(BUNDLE_DONE_COLOR.r, BUNDLE_DONE_COLOR.g,
                        BUNDLE_DONE_COLOR.b, 255);
  renderer.FillRect(
      SDL2pp::Rect(x + padding, y + padding,
                   std::max(0, static_cast<int>((w - 2 * padding) * progress)),
                   std::max(1, h - 2 * padding)));
}

std::pair<int, int>
CommunityCenterView::draw_bundle_items(const BundleState &bundle,
                                       const BundleLayout &layout) {
  int donated = 0;
  int required = 0;
  const std::size_t item_count = std::min<std::size_t>(bundle.items.size(), 4);

  for (std::size_t i = 0; i < item_count; ++i) {
    const BundleItemState &item = bundle.items[i];
    donated += item.donated;
    required += item.required;

    const int cell_x = 314 + static_cast<int>(i % 2) * 95;
    const int cell_y = 20 + static_cast<int>(i / 2) * 68;
    const std::string suffix = std::to_string(i);

    const bool item_done = item.required > 0 && item.donated >= item.required;
    const RGB color = item_done ? BUNDLE_DONE_COLOR : BUNDLE_TEXT_COLOR;

    const int icon_x =
        layout.panel_x + static_cast<int>((cell_x + 30) * layout.scale);
    const int icon_y =
        layout.panel_y + static_cast<int>((cell_y + 15) * layout.scale);
    const int icon_size = static_cast<int>(12 * layout.scale);
    draw_bundle_item_icon(item.type, icon_x, icon_y, icon_size, icon_size);

    const int icon_center_x = icon_x + icon_size / 2;

    const std::string item_name = get_bundle_item_name(item.type);

    CachedText &text = visual.get_cached_text(
        "bundle_item_name" + suffix, item_name, color.r, color.g, color.b);

    visual.draw_text_cached(
        "bundle_item_name_" + suffix, item_name, icon_center_x - text.width / 2,
        icon_y - text.height - 2, color.r, color.g, color.b);

    const std::string quantity =
        std::to_string(item.donated) + " / " + std::to_string(item.required);

    CachedText &txt_quantity = visual.get_cached_text(
        "bundle_item_quantity_" + suffix, quantity, color.r, color.g, color.b);

    visual.draw_text_cached("bundle_item_quantity_" + suffix, quantity,
                            icon_center_x - txt_quantity.width / 2,
                            icon_y + icon_size + 2, color.r, color.g, color.b);
  }

  return {donated, required};
}

std::pair<int, int>
CommunityCenterView::draw_bundle_fight(const BundleState &bundle,
                                       const BundleLayout &layout) {
  SDL2pp::Renderer &renderer = visual.get_renderer();
  const std::pair<std::string, bool> objectives[] = {
      {"Esqueletos", bundle.fight.skeletons_done},
      {"Vampiros", bundle.fight.vampires_done},
      {"Orcos", bundle.fight.orcs_done},
      {"Calavera", bundle.fight.skull_done}};

  int donated = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    const int cell_x = 314 + static_cast<int>(i % 2) * 80;
    const int cell_y = 31 + static_cast<int>(i / 2) * 64;
    const int check_x =
        layout.panel_x + static_cast<int>((cell_x + 10) * layout.scale);
    const int check_y =
        layout.panel_y + static_cast<int>((cell_y + 5) * layout.scale);
    const int check_size = static_cast<int>(12 * layout.scale);

    renderer.SetDrawColor(BUNDLE_TEXT_COLOR.r, BUNDLE_TEXT_COLOR.g,
                          BUNDLE_TEXT_COLOR.b, 255);
    renderer.DrawRect(SDL2pp::Rect(check_x, check_y, check_size, check_size));

    const bool done = objectives[i].second;
    if (done) {
      ++donated;
      renderer.SetDrawColor(BUNDLE_DONE_COLOR.r, BUNDLE_DONE_COLOR.g,
                            BUNDLE_DONE_COLOR.b, 255);
      renderer.FillRect(SDL2pp::Rect(check_x + 2, check_y + 2,
                                     std::max(1, check_size - 4),
                                     std::max(1, check_size - 4)));
    }

    const std::string suffix = std::to_string(i);
    draw_bundle_text(layout, "bundle_fight_name_" + suffix, objectives[i].first,
                     cell_x + 26, cell_y + 2,
                     done ? BUNDLE_DONE_COLOR : BUNDLE_TEXT_COLOR);
    draw_bundle_text(layout, "bundle_fight_state_" + suffix,
                     done ? "Hecho" : "Pendiente", cell_x + 26, cell_y + 25,
                     BUNDLE_TEXT_COLOR);
  }

  return {donated, 4};
}

std::pair<int, int>
CommunityCenterView::draw_bundle_money(const BundleState &bundle,
                                       const BundleLayout &layout) {
  const int donated = bundle.donated_money;
  const int required = bundle.required_money;

  draw_bundle_text(layout, "bundle_money_label", "Oro aportado", 326, 38,
                   BUNDLE_TEXT_COLOR);
  draw_bundle_text(layout, "bundle_money_amount",
                   std::to_string(donated) + " / " + std::to_string(required),
                   326, 67, BUNDLE_TEXT_COLOR);

  const int bar_x = layout.panel_x + static_cast<int>(321 * layout.scale);
  const int bar_y = layout.panel_y + static_cast<int>(111 * layout.scale);
  const int bar_w = static_cast<int>(144 * layout.scale);
  const int bar_h = std::max(5, static_cast<int>(9 * layout.scale));
  draw_progress_bar(bar_x, bar_y, bar_w, bar_h, 2, donated, required);

  return {donated, required};
}

void CommunityCenterView::draw_bundle_summary(const BundleState &bundle,
                                              const BundleLayout &layout,
                                              int donated, int required) {
  const RGB status_color =
      bundle.completed ? BUNDLE_DONE_COLOR : BUNDLE_TEXT_COLOR;

  draw_bundle_text(layout, "bundle_progress_label", "Progreso", 510, 114,
                   BUNDLE_TEXT_COLOR);
  draw_bundle_text(layout, "bundle_progress_amount",
                   std::to_string(donated) + " / " + std::to_string(required),
                   510, 133, status_color);

  const int progress_x = layout.panel_x + static_cast<int>(510 * layout.scale);
  const int progress_y = layout.panel_y + static_cast<int>(154 * layout.scale);
  const int progress_w = static_cast<int>(84 * layout.scale);
  const int progress_h = std::max(4, static_cast<int>(5 * layout.scale));
  draw_progress_bar(progress_x, progress_y, progress_w, progress_h, 1, donated,
                    required);

  draw_bundle_text(layout, "bundle_completion", bundle.completed ? "OK" : "...",
                   542, 29, status_color);

  const std::string status =
      bundle.completed ? "Paquete completado" : "Segui contribuyendo al centro";
  draw_bundle_text(layout, "bundle_status", status, 22, 147, status_color);

  const int screen_w = visual.get_window().GetWidth();
  CachedText &close_help =
      visual.get_cached_text("bundle_close_help", "ESC: cerrar", 255, 255, 255);
  int close_x = (screen_w - close_help.width) / 2;
  int close_y = layout.panel_y + layout.panel_h + 12;
  visual.draw_text_cached("bundle_close_help", "ESC: cerrar", close_x, close_y,
                          255, 255, 255);
}

void CommunityCenterView::draw() {
  if (!open_bundle.has_value()) {
    return;
  }

  const int screen_w = visual.get_window().GetWidth();
  const int screen_h = visual.get_window().GetHeight();
  const float scale = std::min(
      2.0f, std::min((screen_w - 48.0f) / 640.0f, (screen_h - 88.0f) / 180.0f));
  if (scale <= 0.0f) {
    return;
  }

  const int panel_w = static_cast<int>(640 * scale);
  const int panel_h = static_cast<int>(180 * scale);
  const BundleLayout layout{(screen_w - panel_w) / 2, (screen_h - panel_h) / 2,
                            panel_w, panel_h, scale};

  visual.draw_black_overlay();

  SDL2pp::Texture &background = loader.get_texture("community_center");
  visual.get_renderer().Copy(background, SDL2pp::Rect(0, 0, 640, 180),
                             SDL2pp::Rect(layout.panel_x, layout.panel_y,
                                          layout.panel_w, layout.panel_h));

  visual.get_renderer().SetDrawColor(255, 255, 255, 255);
  visual.get_renderer().FillRect(SDL2pp::Rect(layout.panel_x + 320 * scale,
                                              layout.panel_y, 170 * scale,
                                              layout.panel_h));

  const BundleState &bundle = *open_bundle;
  draw_bundle_text(layout, "bundle_title", get_bundle_title(bundle.type), 108,
                   2, BUNDLE_TEXT_COLOR);

  std::pair<int, int> progress{0, 0};
  switch (bundle.type) {
  case BundleType::CROPS:
  case BundleType::METALS:
  case BundleType::ANIMALS:
    progress = draw_bundle_items(bundle, layout);
    break;
  case BundleType::FIGHT:
    progress = draw_bundle_fight(bundle, layout);
    break;
  case BundleType::MONEY:
    progress = draw_bundle_money(bundle, layout);
    break;
  }
  draw_donate_section(bundle, layout);
  draw_bundle_summary(bundle, layout, progress.first, progress.second);
}

void CommunityCenterView::update(const ServerMessage &response) {
  if (open_bundle.has_value() && response.open_bundle.has_value() &&
      !open_bundle->completed && response.open_bundle->completed) {
    audio.play_sfx("complete_bundle");
  }

  open_bundle = std::move(response.open_bundle);
  selected_slot = std::move(response.inventory.selected_slot);
  player_coins = response.inventory.coins;

  selected_item.reset();
  for (const auto &slot : response.inventory.slot_vector) {
    if (slot.index == selected_slot) {
      selected_item = slot.type;
      break;
    }
  }
}

bool CommunityCenterView::is_open() const { return open_bundle.has_value(); }

void CommunityCenterView::close() {
  open_bundle.reset();
  donate_btn.set_rect(0, 0, 0, 0);
}

uint8_t CommunityCenterView::get_selected_slot() const { return selected_slot; }

bool CommunityCenterView::handle_mouse_event(const SDL_Event &e) {
  if (!open_bundle.has_value()) {
    return false;
  }

  if (e.type == SDL_MOUSEMOTION) {
    donate_btn.update_is_hovered(e.motion.x, e.motion.y);
    return false;
  }

  if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
    int mx = static_cast<int>(e.button.x);
    int my = static_cast<int>(e.button.y);

    if (donate_btn.is_clicked(mx, my)) {
      return true;
    }
  }
  return false;
}

void CommunityCenterView::draw_donate_section(const BundleState &bundle,
                                              const BundleLayout &layout) {
  const bool is_item_bundle =
      (bundle.type == BundleType::CROPS || bundle.type == BundleType::METALS ||
       bundle.type == BundleType::ANIMALS);
  const bool is_money = (bundle.type == BundleType::MONEY);

  if ((!is_item_bundle && !is_money) || bundle.completed) {
    donate_btn.set_rect(0, 0, 0, 0);
    return;
  }

  constexpr float TREE_X = 22.0f;
  constexpr float TREE_Y = 24.0f;
  constexpr float TREE_W = 274.0f;
  constexpr float TREE_H = 118.0f;

  const int center_x =
      layout.panel_x + static_cast<int>((TREE_X + TREE_W / 2.0) * layout.scale);
  const int center_y =
      layout.panel_y + static_cast<int>((TREE_Y + TREE_H / 2.0) * layout.scale);

  SDL2pp::Texture &texture = loader.get_texture("community_center");

  if (is_item_bundle) {
    const int slot_size = static_cast<int>(28 * layout.scale);
    const int slot_x = center_x - slot_size / 2;
    const int slot_y = center_y - slot_size - static_cast<int>(4 * layout.scale);

    visual.get_renderer().Copy(
        texture, ITEM_SLOT_SRC,
        SDL2pp::Rect(slot_x, slot_y, slot_size, slot_size));

    if (selected_item.has_value() &&
        bundle_item_sprites.find(*selected_item) != bundle_item_sprites.end()) {
      const int icon_size = static_cast<int>(18 * layout.scale);
      const int icon_x = center_x - icon_size / 2;
      const int icon_y = slot_y + (slot_size - icon_size) / 2;
      draw_bundle_item_icon(*selected_item, icon_x, icon_y, icon_size, icon_size);

      const std::string item_name = get_bundle_item_name(*selected_item);
      CachedText &name_txt = visual.get_cached_text(
          "bundle_selected_item_name", item_name, BUNDLE_TEXT_COLOR.r,
          BUNDLE_TEXT_COLOR.g, BUNDLE_TEXT_COLOR.b);

      visual.draw_text_cached("bundle_selected_item_name", item_name,
                              center_x - name_txt.width / 2,
                              slot_y - name_txt.height / 2, BUNDLE_TEXT_COLOR.r,
                              BUNDLE_TEXT_COLOR.g, BUNDLE_TEXT_COLOR.b);
    }
  } else {
    const std::string coins_str = "Tu oro: " + std::to_string(player_coins);
    CachedText &coins_txt = visual.get_cached_text(
        "bundle_player_coins", coins_str, BUNDLE_TEXT_COLOR.r,
        BUNDLE_TEXT_COLOR.g, BUNDLE_TEXT_COLOR.b);

    visual.draw_text_cached("bundle_player_coins", coins_str,
                            center_x - coins_txt.width / 2,
                            center_y - coins_txt.height -
                                static_cast<int>(8 * layout.scale),
                            BUNDLE_TEXT_COLOR.r, BUNDLE_TEXT_COLOR.g,
                            BUNDLE_TEXT_COLOR.b);
  }

  const int btn_w = static_cast<int>(84 * layout.scale);
  const int btn_h = static_cast<int>(28 * layout.scale);
  const int btn_x = center_x - btn_w / 2;
  const int btn_y = center_y + static_cast<int>(6 * layout.scale);

  donate_btn.set_rect(btn_x, btn_y, btn_w, btn_h);
  donate_btn.draw(visual);
  texture.SetColorMod(255, 255, 255);

  CachedText &btn_txt = visual.get_cached_text(
      "bundle_donate_level", "Donar", BUNDLE_TEXT_COLOR.r, BUNDLE_TEXT_COLOR.g,
      BUNDLE_TEXT_COLOR.b);

  visual.draw_text_cached(
      "bundle_donate_level", "Donar", btn_x + (btn_w - btn_txt.width) / 2,
      btn_y + (btn_h - btn_txt.height) / 2, BUNDLE_TEXT_COLOR.r,
      BUNDLE_TEXT_COLOR.g, BUNDLE_TEXT_COLOR.b);
}


bool CommunityCenterView::is_money_bundle() const {
  return open_bundle.has_value() && open_bundle->type == BundleType::MONEY;
} 

uint32_t CommunityCenterView::get_player_coins() const {
  return player_coins;
}

