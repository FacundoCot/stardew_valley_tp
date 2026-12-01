#include "menu_games_monitor.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "client_action.h"
#include "../common_src/paths.h"

MenuGamesMonitor::MenuGamesMonitor(
    WorldCatalog& catalog_param,
    ClientRegistry& registry_param,
    const GameConfig& config_param,
    const EnemyConfig& enemy_config_param):
    catalog(catalog_param),
    registry(registry_param),
    config(config_param),
    enemy_config(enemy_config_param),
    save_disc(SAVES_DIR)
{
    for (const std::string& code : save_disc.list_saves()) {
        GameSaveData data = save_disc.load(code);

        int saved_code = std::stoi(code);
        if (saved_code >= next_game_code) {
            next_game_code = saved_code + 1;
        }

        saved_games.emplace(code, std::move(data));
    }
}

GameRuntime& MenuGamesMonitor::load_game_unlocked(const std::string& game_code) {
    const auto loaded = games.find(game_code);
    if (loaded != games.end()) {
        return *loaded->second;
    }

    const auto saved = saved_games.find(game_code);
    if (saved == saved_games.end()) {
        throw std::invalid_argument("no existe la partida " + game_code);
    }
    const GameSaveData& data = saved->second;

    // TODO: el guardado debe persistir el nombre del mundo.
    auto game = std::make_shared<Game>(catalog.get(data.world_name), config, enemy_config);
    game->restore_save_data(data);

        auto runtime = std::make_unique<GameRuntime>(
        registry, save_disc, game_code, game,
        data.game_name, data.owner_name, data.world_name, data.multiplayer);
        GameRuntime& ref = *runtime;
    games[game_code] = std::move(runtime);
    saved_games.erase(game_code);
    return ref;
}

GameRuntime::GameRuntime(ClientRegistry& registry,
                         SaveDisc& save_disc,
                         std::string game_code_param,
                         std::shared_ptr<Game> game_param,
                         std::string game_name_param,
                         std::string owner_name_param,
                         std::string world_name_param,
                         bool multiplayer_param):
        game(std::move(game_param)),
        game_code(std::move(game_code_param)),
        game_name(std::move(game_name_param)),
        owner_name(std::move(owner_name_param)),
        world_name(std::move(world_name_param)),
        multiplayer(multiplayer_param),
        // construye game manager con la mayoria de los parametros que recibe
        manager(registry, game, save_disc, game_code,
                game_name, owner_name, world_name, multiplayer),
        loop(manager, game->get_actions_queue()) {
    
    //construye game loop y lo arranca, ya empieza a mandar estado a los clientes
    loop.start();
}

MenuResult MenuGamesMonitor::create_game(int client_id,
                                        const std::string& world_name,
                                        const std::string& game_name,
                                        const std::string& player_name,
                                        const CharacterAppearance& appearance){
    std::lock_guard<std::mutex> lock(mtx);
    std::shared_ptr<Game> game;
    try {
        game = std::make_shared<Game>(catalog.get(world_name), config, enemy_config);
    } catch (const std::exception& err) {
        return MenuResult{false,
                          std::string("No se pudo cargar el mapa: ") + err.what(),
                          "", nullptr};
    }

    if (!game->add_player_auto(client_id, player_name, appearance))
    {
        return MenuResult{false, "No hay lugar en el mapa", "", nullptr};
    }
    
    std::string code = std::to_string(next_game_code++);

    games[code] = std::make_unique<GameRuntime>(registry, save_disc, code, game,
            game_name, player_name, world_name, false);

    auto join = std::make_shared<JoinAction>();
    join->set_client_id(client_id);
    //hacemos esto para que al jugador que creo la partida se le envie el estado inicial de la partida
    //ya que aunque se lo haya agregado desde un principio, no se habia iniciado la partida
    //sin esto tendria que esperar a alguna actualizacion de mundo
    game->get_actions_queue().push(join);
    
    return MenuResult{true, "", code, game};
}

MenuResult MenuGamesMonitor::join_game(int client_id,
                                       const std::string& game_code,
                                       const std::string& player_name,
                                       const CharacterAppearance& appearance) {

    std::lock_guard<std::mutex> lock(mtx);

    // Chequeo de duenio con los datos guardados, antes de cargar el mundo.
    bool multiplayer = false;
    std::string owner_name;
    if (const auto it = games.find(game_code); it != games.end()) {
        multiplayer = it->second->game->is_multiplayer();
        owner_name = it->second->owner_name;
    } else if (const auto saved = saved_games.find(game_code); saved != saved_games.end()) {
        multiplayer = saved->second.multiplayer;
        owner_name = saved->second.owner_name;
    } else {
        return MenuResult{false, "No existe una partida con ese codigo", "", nullptr};
    }

    if (!multiplayer && player_name != owner_name) {
        return MenuResult{false, "Solo el duenio puede entrar a esta partida", "", nullptr};
    }

    std::shared_ptr<Game> game;
    try {
        game = load_game_unlocked(game_code).game;
    } catch (const std::exception& err) {
        return MenuResult{false, std::string("No se pudo cargar la partida: ") + err.what(), "", nullptr};
    }

    if (!game->add_player_auto(client_id, player_name, appearance)) {
        return MenuResult{false, "No hay lugar en la partida", "", nullptr};
    }

    auto join = std::make_shared<JoinAction>();
    join->set_client_id(client_id);
    game->get_actions_queue().push(join);

    return MenuResult{true, "", game_code, game};
}


ServerMessage MenuGamesMonitor::list_games(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);

    ServerMessage msg{};
    msg.type = MessageType::GAMES_LIST;

    for (const auto& [code, runtime] : games) {
        const auto appearance = runtime->game->appearance_for(username);

        if (!appearance) {
            continue;
        }

        GameInfoForMenu info{};
        info.game_code = code;
        info.game_name = runtime->game_name;
        info.owner_name = runtime->owner_name;
        info.multiplayer = runtime->game->is_multiplayer();
        info.player_name = username;
        info.appearance = *appearance;

        msg.games.push_back(info);
    }

    for (const auto& [code, data] : saved_games) {

        for (const PlayerSaveData& player : data.players) {

            if (player.name == username) {
                GameInfoForMenu info{};
                info.game_code = code;
                info.game_name = data.game_name;
                info.owner_name = data.owner_name;
                info.multiplayer = data.multiplayer;
                info.player_name = player.name;
                info.appearance = player.appearance;

                msg.games.push_back(info);
                break;
            }
        }
    }

    return msg;
}

ServerMessage MenuGamesMonitor::list_maps() {
    ServerMessage msg{};
    msg.type = MessageType::MAPS_LIST;
    msg.maps = catalog.list_maps();

    return msg;
}
