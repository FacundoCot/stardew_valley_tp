#ifndef CLIENT_H
#define CLIENT_H

#include "../../common_src/chronometer.h"
#include "../../common_src/messages.h"
#include "../../common_src/queue.h"
#include "../client_protocol.h"
#include "../receiver.h"
#include "../sender.h"
#include "audio_manager.h"
#include "button.h"
#include "camera.h"
#include "chat_view.h"
#include "clock.h"
#include "eventhandler.h"
#include "health_energy.h"
#include "inventory.h"
#include "map_visual.h"
#include "menu_in_game.h"
#include "player_visual.h"
#include "visual.h"
#include "game_ender.h"
#include "chest_view.h"
#include "gift_receiver.h"
#include "enemy_view.h"

#include <SDL2pp/Rect.hh>
#include <vector>

class Client {

private:
  Queue<ServerMessage> &responses;
  Queue<ClientMessage> commands;

  ClientProtocol &protocol;
  Sender sender;

  AudioManager audio;
  std::vector<PlayerState> players;
  PlayerState self;
  Camera camera;
  Visual visual;
  Loader loader;
  PlayerVisual p_visual;
  HealthEnergy h_and_e;
  Clock clock;
  Inventory inventory;
  MenuInGame menu_game;
  ChatView chat;
  EventHandler e_handler;
  GameEnder game_ender;
  ChestView chest_view;  
  GiftReceiver gift_receiver;
  EnemyView enemy_visual;
  std::vector<EnemyState> enemies;
  std::vector<ProjectileState> projectiles;
  std::vector<OreState> depleted_ores;

  ZoneId zone_player = ZoneId::HOUSE_ZONE;

  ClientState current_state = ClientState::PLAYING;

  uint8_t r = 255;
  uint8_t g = 255;
  uint8_t b = 255;

  bool first_update = true;
  uint32_t prev_coins = 0;
  uint16_t prev_health = 0;

  bool running = true;
  bool was_intentional = false;
  int volume_music = 10;

  void stop();

public:
  Client(Queue<ServerMessage> &responses, ClientProtocol &protocol);

  void run();
  void simulate_it(Button &btn, int &it, MapVisual &m_visual);

  void render(Button &btn, int &it, MapVisual &m_visual);

  void update(ServerMessage &response, MapVisual &m_visual);

  ~Client();
};

#endif
