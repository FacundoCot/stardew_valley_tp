#include "eventhandler.h"
#include "../../common_src/messages.h"
#include "button.h"
#include "camera.h"
#include "menu_in_game.h"
#include "visual.h"
#include "audio_manager.h"

#include <SDL2/SDL.h>
#include <stdexcept>

EventHandler::EventHandler(MenuInGame &menu, ChatView &chat, AudioManager& audio)
    : menu(menu), chat(chat), audio(audio) {}

ClientMessage EventHandler::get_event_to_protocol(const SDL_Event &e,
                                                  ClientMessage &msg) {
  if (is_select_slot(e)) {
    return select_slot(e, msg);
  }

  switch (e.key.keysym.sym) {
  case (SDLK_w):
    msg.type = ActionType::MOVE;
    msg.direction = Direction::UP;
    return msg;

  case (SDLK_s):
    msg.type = ActionType::MOVE;
    msg.direction = Direction::DOWN;
    return msg;

  case (SDLK_a):
    msg.type = ActionType::MOVE;
    msg.direction = Direction::LEFT;
    return msg;

  case (SDLK_d):
    msg.type = ActionType::MOVE;
    msg.direction = Direction::RIGHT;
    return msg;

  default:
    msg.type = ActionType::NULL_ACTION;
    return msg;
  }
}

ClientMessage EventHandler::get_next_event(const SDL_Event &e, Visual &visual,
                                           Camera &camera, ClientState &state,
                                           Button &btn, MapVisual &m_visual, GameEnder& g_ender,
                                           ChestView& chest_v, GiftReceiver& g_receiver) {
  ClientMessage msg;
  if (e.type == SDL_QUIT) {
    msg.type = ActionType::DISCONNECT;
    return msg;
  }
  switch (state) {
  case (ClientState::DAY_ENDED):
    return get_mouse_event(e, btn, state);

  case (ClientState::WAITING_OTHER_PLAYERS):
    msg.type = ActionType::NULL_ACTION;
    return msg;

  case (ClientState::PLAYING): {
    if (e.type == SDL_KEYDOWN) {
      change_window_dimension(e, visual, camera);
    }

    if (g_receiver.has_pending_gift()) {
      return g_receiver.handle_event(e);
    }

    if (g_ender.has_game_end()) {
      msg.type = ActionType::NULL_ACTION;

      if (chat.is_chat_open()) {
        chat.toggle();
      }
      
      if (e.type == SDL_KEYDOWN) {
        if (e.key.keysym.sym == SDLK_ESCAPE && e.key.repeat == 0) {
          msg.type = ActionType::DISCONNECT;
          return msg;
        }
      }

      return msg;
    }

    if (chest_v.is_open()) {
      return chest_v.handle_event(e);
    }

    if (m_visual.has_open_bundle()) {
      msg.type = ActionType::NULL_ACTION;

      if (e.type == SDL_KEYDOWN) {
        if (e.key.keysym.sym == SDLK_ESCAPE && e.key.repeat == 0) {
          m_visual.close_bundle();
          msg.type = ActionType::CLOSE_BUNDLE;
          return msg;
        }
        if (is_select_slot(e)) {
          return select_slot(e, msg);
        }
        return msg;
      }
      if (m_visual.handle_bundle_mouse_event(e)) {
        if (m_visual.is_money_bundle()) {
          uint32_t coins = m_visual.get_player_coins();
          if (coins > 0) {
            msg.type = ActionType::DONATE_MONEY;
            msg.quantity = coins;
          } 
        } else {
            msg.type = ActionType::DONATE_ITEM;
            msg.slot_index = m_visual.get_selected_slot();
          }
        
        msg.slot_index = m_visual.get_selected_slot();
      }

      return msg;
    }

    if (m_visual.handle_bundle_mouse_event(e)) {
      msg.type = ActionType::DONATE_ITEM;
      msg.slot_index = m_visual.get_selected_slot();
      return msg;
    }

    if (chat.is_chat_open()) {
      return send_chat_action(e);
    }
    if (menu.is_menu_open()) {
      return handle_menu_event(e);
    }
    return handle_gameplay_event(e, m_visual);
  }
  default:
    return {};
  }
}

bool EventHandler::is_disconnect(const SDL_Event &e) {
  return e.type == SDL_QUIT;
}

ClientMessage EventHandler::toggle_menu_or_send_action(const SDL_Event &e,
                                                       ClientMessage &msg) {
  if (e.key.keysym.sym == SDLK_ESCAPE && e.key.repeat == 0) {
    menu.toggle();
    msg.type = ActionType::NULL_ACTION;
    return msg;
  }

  if (!menu.is_menu_open()) {
    return get_event_to_protocol(e, msg);
  }
  msg.type = ActionType::NULL_ACTION;
  return msg;
}

ClientMessage EventHandler::handle_menu_event(const SDL_Event &e) {
  ClientMessage msg;
  msg.type = ActionType::NULL_ACTION;

  if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE &&
      e.key.repeat == 0) {
    menu.toggle();
    return msg;
  }

  MenuAction action = menu.handle_mouse_event(e);
  if (action == MenuAction::EXIT) {
    msg.type = ActionType::DISCONNECT;

  } else if (action == MenuAction::ENABLE_MULTP) {
    msg.type = ActionType::ENABLE_MULTIPLAYER;
  } else if (action == MenuAction::MUSIC_DOWN) {
    audio.modify_music_volume(-12);
  } else if (action == MenuAction::MUSIC_UP) {
    audio.modify_music_volume(12);
  } else if (action == MenuAction::SFX_DOWN) {
    audio.modify_sfx_volume(-12);
  } else if (action == MenuAction::SFX_UP) {
    audio.modify_sfx_volume(12);
  }

  return msg;
}

ClientMessage EventHandler::send_chat_action(const SDL_Event &e) {
  ClientMessage msg;
  msg.type = ActionType::NULL_ACTION;

  if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE &&
      e.key.repeat == 0) {
    chat.toggle();
    return msg;
  }

  auto text_to_send = chat.handle_text_event(e);

  if (text_to_send.has_value()) {
    msg.type = ActionType::CHAT;
    msg.chat_text = *text_to_send;
  }

  return msg;
}

ClientMessage EventHandler::handle_gameplay_event(const SDL_Event &e,
                                                  MapVisual &m_visual) {
  ClientMessage msg;
  msg.type = ActionType::NULL_ACTION;

  if (e.type == SDL_KEYDOWN) {
    if (e.key.keysym.sym == SDLK_ESCAPE && e.key.repeat == 0) {
      menu.toggle();
      return msg;
    }
    if (e.key.keysym.sym == SDLK_RETURN && e.key.repeat == 0) {
      chat.toggle();
      audio.play_sfx("open_chat");
      return msg;
    }
    return get_event_to_protocol(e, msg);
  }

  if (chat.handle_click(e)) {
    chat.toggle();
    audio.play_sfx("open_chat");
    return msg;
  }

  auto cell = m_visual.get_mouse_event(e);
  if (cell.has_value()) {
    msg.type = ActionType::INTERACT;
    msg.target_cell_x = cell->first;
    msg.target_cell_y = cell->second;
  }

  return msg;
}

void EventHandler::change_window_dimension(const SDL_Event &e, Visual &visual,
                                           Camera &camera) {
  if (e.key.keysym.sym == SDLK_F11) {
    SDL2pp::Window &w = visual.get_window();
    bool fulscreen = visual.get_is_fulscreen();

    if (e.key.repeat == 0) {
      if (fulscreen) {
        w.SetFullscreen(0);
        w.SetSize(1280, 720);
        w.SetPosition(SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        camera.set_dimensions(1280, 720);
      } else {
        w.SetFullscreen(SDL_WINDOW_FULLSCREEN_DESKTOP);
        camera.set_dimensions(w.GetWidth(), w.GetHeight());
      }
      visual.set_is_fulscreen();
    }
  }
}

bool EventHandler::is_select_slot(const SDL_Event &e) {
  return e.key.keysym.sym >= (SDLK_1) && e.key.keysym.sym <= (SDLK_9);
}

ClientMessage EventHandler::select_slot(const SDL_Event &e,
                                        ClientMessage &msg) {
  msg.type = ActionType::SELECT_SLOT;
  msg.slot_index = e.key.keysym.sym - SDLK_1;
  audio.play_sfx("change_slot");
  return msg;
}

ClientMessage EventHandler::get_mouse_event(const SDL_Event &e, Button &btn,
                                            ClientState &state) {
  ClientMessage msg;
  if (e.type == SDL_MOUSEMOTION) {
    btn.update_is_hovered(e.motion.x, e.motion.y);

  } else if (e.type == SDL_MOUSEBUTTONDOWN &&
             e.button.button == SDL_BUTTON_LEFT) {
    int mouse_x = static_cast<int>(e.button.x);
    int mouse_y = static_cast<int>(e.button.y);

    if (btn.is_clicked(mouse_x, mouse_y) && state == ClientState::DAY_ENDED) {
      msg.type = ActionType::CONFIRM_NEXT_DAY;
      state = ClientState::WAITING_OTHER_PLAYERS;
      return msg;
    }
  }
  msg.type = ActionType::NULL_ACTION;
  return msg;
}
