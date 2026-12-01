#ifndef SERVER_STRUCTS_H
#define SERVER_STRUCTS_H

#include <memory>

#include "game.h"
#include "game_manager.h"
#include "game_loop.h"
#include "client_registry.h"

//agrupa todos los componentes necesarios para que una partida funcione
//construir relacionar y mantener vivos los componentes
struct GameRuntime {
    std::shared_ptr<Game> game;
    std::string game_code;
    std::string game_name;
    std::string owner_name;
    std::string world_name;
    bool multiplayer;
    //como gameloop esta despues de gamemanager, se hace join de loop
    //antes de destruir los objetos que usa
    GameManager manager;
    GameLoop loop;

    GameRuntime(ClientRegistry& registry,
                SaveDisc& save_disc,
                std::string game_code_param,
                std::shared_ptr<Game> game_param,
                std::string game_name_param,
                std::string owner_name_param,
                std::string world_name_param,
                bool multiplayer_param);
};

struct MenuResult {
  bool success;
  std::string error;
  std::string game_code;
  std::shared_ptr<Game> game;
};

#endif
