#ifndef EVENTHANDLER_H
#define EVENTHANDLER_H

#include <SDL2/SDL.h>

#include "../../common_src/messages.h"
#include "button.h"
#include "camera.h"
#include "chat_view.h"
#include "map_visual.h"
#include "menu_in_game.h"
#include "visual.h"
#include "game_ender.h"
#include "chest_view.h"
#include "gift_receiver.h"

class EventHandler {
private:
  MenuInGame &menu;
  ChatView &chat;
  AudioManager& audio;

  ClientMessage get_event_to_protocol(const SDL_Event &e, ClientMessage &msg);
  ClientMessage select_slot(const SDL_Event &e, ClientMessage &msg);
  ClientMessage send_chat_action(const SDL_Event &e);
  ClientMessage toggle_menu_or_send_action(const SDL_Event &e,
                                           ClientMessage &msg);
  ClientMessage handle_menu_event(const SDL_Event &e);
  ClientMessage handle_gameplay_event(const SDL_Event &e, MapVisual &m_visual);
  bool is_select_slot(const SDL_Event &e);

public:
  explicit EventHandler(MenuInGame &menu, ChatView &chat, AudioManager& audio);
  ClientMessage get_next_event(const SDL_Event &e, Visual &visual,
                               Camera &camera, ClientState &state, Button &btn,
                               MapVisual &m_visual, GameEnder& g_ender, ChestView& chest_v, GiftReceiver& g_receiver);
  bool is_disconnect(const SDL_Event &e);
  void change_window_dimension(const SDL_Event &e, Visual &visual,
                               Camera &camera);
  ClientMessage get_mouse_event(const SDL_Event &e, Button &btn,
                                ClientState &state);
};

#endif
