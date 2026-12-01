#ifndef VISUAL_H
#define VISUAL_H

#include <SDL2pp/SDL2pp.hh>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

struct CachedText {
  std::string text;

  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;

  std::unique_ptr<SDL2pp::Texture> texture;

  int width = 0;
  int height = 0;
};

class Visual {
private:
  SDL2pp::SDL sdl;
  SDL2pp::Window window;
  SDL2pp::Renderer renderer;
  SDL2pp::SDLTTF ttf;
  SDL2pp::Font font;
  bool is_fulscreen;

  std::unordered_map<std::string, CachedText> text_cache;

public:
  Visual(const std::string &title, const int &width, const int &height);
  SDL2pp::Renderer &get_renderer();
  SDL2pp::Window &get_window();
  void draw(SDL2pp::Texture &texture, int &src_x, int &src_y, int &src_h,
            int &src_w, int &dest_x, int &dest_y, int &dest_w, int &dest_h,
            SDL_RendererFlip = SDL_FLIP_NONE);

  void draw_rotate(SDL2pp::Texture &texture, int &src_x, int &src_y, int &src_h,
                   int &src_w, int &dest_x, int &dest_y, int &dest_w,
                   int &dest_h, double angle, int &pivot_x, int &pivot_y);

  void draw_text(const std::string &text, int &x, int &y, uint8_t &r,
                 uint8_t &g, uint8_t &b);
  void draw_black_overlay();
  void draw_text_centered(const std::string &text, uint8_t &r, uint8_t &g,
                          uint8_t &b);

  CachedText &get_cached_text(const std::string &id, const std::string text,
                              uint8_t r, uint8_t g, uint8_t b);

  void draw_text_cached(const std::string id, const std::string text,
                        const int &x, const int &y, uint8_t r, uint8_t g,
                        uint8_t b);

  bool get_is_fulscreen();
  void set_is_fulscreen();
  void clean();
  void present();
  void set_scale(float &zoom);
};

#endif
