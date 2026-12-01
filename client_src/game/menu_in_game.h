#ifndef MENU_IN_GAME_H
#define MENU_IN_GAME_H

#include "visual.h"
#include "loader.h"
#include "button.h"
#include "../../common_src/messages.h"
#include <SDL2/SDL.h>
#include <string>

enum class MenuAction {NONE, ENABLE_MULTP, EXIT, MUSIC_DOWN, MUSIC_UP, SFX_UP, SFX_DOWN};

class MenuInGame {

private:

Visual& visual;
Loader& loader;
bool is_open = false;
bool is_multiplayer_enabled = false;

SDL2pp::Texture& menu_t;
Button btn_enable_multiplayer;
Button btn_exit;
SDL2pp::Rect menu;


Button btn_music_down;
Button btn_music_up;
Button btn_sfx_down;
Button btn_sfx_up;

 
static constexpr SDL2pp::Rect SRC_MUSIC_DOWN{352, 119, 307, 232};
static constexpr SDL2pp::Rect SRC_MUSIC_UP{721, 121, 298, 232};
static constexpr SDL2pp::Rect SRC_SFX_DOWN{357, 410, 307, 238};
static constexpr SDL2pp::Rect SRC_SFX_UP{715, 413, 304, 238};


SDL2pp::Texture& box_code_t;

SDL2pp::Font font;
std::optional<SDL2pp::Texture> code_texture;


int SRC_X_MENU = 0;
int SRC_Y_MENU = 0;

int SRC_X_EXIT = 0;
int SRC_Y_EXIT = 0;

void set_game_code(const std::string& game_code);

public:
MenuInGame(Visual& visual, Loader& loader);

void display_menu();
void toggle();
void update(const std::string& game_code);
bool is_menu_open() const;
MenuAction handle_mouse_event(const SDL_Event& e);

};

#endif