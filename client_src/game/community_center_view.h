#ifndef COMMUNITY_CENTER_VIEW_H
#define COMMUNITY_CENTER_VIEW_H

#include "../../common_src/messages.h"
#include "audio_manager.h"
#include "button.h"
#include "loader.h"
#include "visual.h"

#include <SDL2pp/SDL.hh>
#include <map>
#include <optional>
#include <string>
#include <utility>

class CommunityCenterView {
private:
  Visual &visual;
  Loader &loader;
  AudioManager& audio;

  std::optional<BundleState> open_bundle;
  uint8_t selected_slot;
  std::optional<ItemType> selected_item;

  Button donate_btn;
  uint32_t player_coins = 0;

  static constexpr SDL2pp::Rect DONATE_BTN_SRC{503, 108, 99, 48};
  static constexpr SDL2pp::Rect ITEM_SLOT_SRC{512, 244, 18, 18};

  struct BundleLayout {
    int panel_x;
    int panel_y;
    int panel_w;
    int panel_h;
    float scale;
  };

  struct RGB {
    uint8_t r;
    uint8_t g;
    uint8_t b;
  };

  struct BundleItemSprite {
    std::string sheet;
    SDL2pp::Rect src;
  };

  static constexpr RGB BUNDLE_TEXT_COLOR{72, 43, 25};
  static constexpr RGB BUNDLE_DONE_COLOR{47, 112, 48};

  const std::map<ItemType, BundleItemSprite> bundle_item_sprites = {
      // Cultivos: sprites de los objetos, no de las plantas creciendo.
      {ItemType::STRAWBERRY, {"crops", SDL2pp::Rect(128, 17, 14, 14)}},
      {ItemType::ONION, {"crops", SDL2pp::Rect(128, 113, 14, 14)}},
      {ItemType::POTATO, {"crops", SDL2pp::Rect(128, 81, 14, 14)}},
      {ItemType::PUMPKIN, {"crops", SDL2pp::Rect(128, 48, 14, 14)}},

      // Minerales: cada fila de ore.png corresponde a un mineral.
      {ItemType::SILVER, {"ore", SDL2pp::Rect(0, 0, 32, 32)}},
      {ItemType::COAL, {"ore", SDL2pp::Rect(0, 32, 32, 32)}},
      {ItemType::LAPIS_LAZULI, {"ore", SDL2pp::Rect(0, 64, 32, 32)}},
      {ItemType::GOLD, {"ore", SDL2pp::Rect(0, 96, 32, 32)}},

      // Productos animales.
      {ItemType::MILK, {"milk", SDL2pp::Rect(0, 0, 10, 12)}},
      {ItemType::EGG, {"chicken", SDL2pp::Rect(4, 38, 9, 9)}}};

  void draw_donate_section(const BundleState &bundle,
                           const BundleLayout &layout);
  void draw_bundle_item_icon(ItemType type, int x, int y, int w, int h);
  std::string get_bundle_item_name(ItemType type) const;
  std::string get_bundle_title(BundleType type) const;
  void draw_bundle_text(const BundleLayout &layout, const std::string &id,
                        const std::string &text, int source_x, int source_y,
                        RGB color);
  void draw_progress_bar(int x, int y, int w, int h, int padding, int donated,
                         int required);
  std::pair<int, int> draw_bundle_items(const BundleState &bundle,
                                        const BundleLayout &layout);
  std::pair<int, int> draw_bundle_fight(const BundleState &bundle,
                                        const BundleLayout &layout);
  std::pair<int, int> draw_bundle_money(const BundleState &bundle,
                                        const BundleLayout &layout);
  void draw_bundle_summary(const BundleState &bundle,
                           const BundleLayout &layout, int donated,
                           int required);



public:
  CommunityCenterView(Visual &visual, Loader &loader, AudioManager& audio);
  
  bool is_money_bundle() const;
  uint32_t get_player_coins() const;

  void update(const ServerMessage &reponse);
  void draw();
  bool is_open() const;
  void close();
  bool handle_mouse_event(const SDL_Event &e);
  uint8_t get_selected_slot() const;
};

#endif
