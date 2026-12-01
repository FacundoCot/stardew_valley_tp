#include "game_ender.h"


GameEnder::GameEnder(Visual& visual, Loader& loader) : visual(visual), loader(loader) {}


void GameEnder::display_end_scene() {
    if (!has_ended) {
        return;
    }

    SDL2pp::Texture& end_screen_tex = loader.get_texture("end_screen");

    int screen_w = visual.get_window().GetWidth();
    int screen_h = visual.get_window().GetHeight();

    float scale = 0.5f;

    int dest_w = static_cast<int>(end_screen_tex.GetWidth() * scale);
    int dest_h = static_cast<int>(end_screen_tex.GetHeight() * scale);

    int dest_x = (screen_w - dest_w) / 2 ;
    int dest_y = (screen_h - dest_h) / 2;

    SDL2pp::Rect dest(dest_x, dest_y, dest_w, dest_h);

    visual.get_renderer().Copy(end_screen_tex, SDL2pp::NullOpt, dest);

}

void GameEnder::update(const ServerMessage& response) {
    has_ended = response.game_completed;
}

bool GameEnder::has_game_end() {
    return has_ended;
}