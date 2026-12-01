#include "game_manager.h"

#include <sstream>
#include <utility>

GameManager::GameManager(
    ClientRegistry &registry_param, std::shared_ptr<Game> game_param,
    SaveDisc &save_disc_param, const std::string &game_code_param,
    const std::string &game_name_param, const std::string &owner_name_param,
    const std::string &world_name_param, bool multiplayer_param)
    : registry(registry_param), game(std::move(game_param)),
      save_disc(save_disc_param), game_code(game_code_param),
      game_name(game_name_param), owner_name(owner_name_param),
      world_name(world_name_param), multiplayer(multiplayer_param) {}

void GameManager::send_state() {
    for (int id : game->player_ids()) {
        ServerMessage state = game->game_state(id);
        registry.send(id, state);
    }
    notify_completed_bundles();
}

void GameManager::tick(float dt) {
  game->update(dt);
  send_state();
}

void GameManager::move_player(int client_id, Direction direction) {
  // Si el movimiento es invalido, Game no cambia nada y no se manda estado.
  if (game->move_player(client_id, direction)) {
    send_state();
  }
}

void GameManager::join_player(int /*no se necesita el client_id*/) {
  send_state();
}

void GameManager::disconnect_client(int client_id) {
  if (game->remove_player(client_id) && !game->is_empty()) {
    send_state();
    try_start_next_day();
  }
}

/*
void GameManager::send_inventory(int client_id) {
    ServerMessage msg{};
    msg.type = MessageType::INVENTORY_STATE;
    msg.inventory = game->inventory_state(client_id);

    registry.send(client_id, msg);
}

void GameManager::send_time(int client_id) {
    ServerMessage msg{};
    msg.type = MessageType::TIME_STATE;
    msg.time = game->time_state();

    registry.send(client_id, msg);
}

void GameManager::send_time_global() {
    ServerMessage msg{};
    msg.type = MessageType::TIME_STATE;
    msg.time = game->time_state();

    for (int id : game->player_ids()) {
        registry.send(id, msg);
    }
}
*/

void GameManager::send_chat_global(const std::string &name,
                                   const std::string &text) {

  ServerMessage msg{};
  msg.type = MessageType::CHAT_MESSAGE;
  msg.chat.kind = ChatKind::PUBLIC;
  msg.chat.sender = name;
  msg.chat.text = text;

  for (int id : game->player_ids()) {
    registry.send(id, msg);
  }
}

void GameManager::send_system_message(int client_id, const std::string &text) {
  ServerMessage msg{};

  msg.type = MessageType::CHAT_MESSAGE;
  msg.chat.kind = ChatKind::SYSTEM;
  msg.chat.sender = "Server";
  msg.chat.text = text;

  registry.send(client_id, msg);
}

void GameManager::send_chat_private(int client_id, const std::string &sender,
                                    const std::string &text) {
  std::istringstream stream(text);

  std::string receiver;
  stream >> receiver;

  if (receiver.size() <= 1) {
    send_system_message(client_id, "invalid receiver");
    return;
  }

  receiver.erase(0, 1); // Quitamos el @

  std::string message;
  std::getline(stream >> std::ws, message);

  if (message.empty()) {
    send_system_message(client_id, "empty message");
    return;
  }

  int receiver_id;

  if (!game->name_to_client_id(receiver_id, receiver)) {
    send_system_message(client_id, "disconnected or non-existent player");
    return;
  }

  ServerMessage msg{};
  msg.type = MessageType::CHAT_MESSAGE;
  msg.chat.kind = ChatKind::PRIVATE;
  msg.chat.sender = sender;
  msg.chat.text = message;

  registry.send(receiver_id, msg);
}

void GameManager::handle_command(int client_id, const std::string &text) {
    std::istringstream stream(text);

    std::string command;
    stream >> command;

    if (command == "/cheat") {
        handle_cheat(client_id, stream);
        return;
    }

    if (command == "/consultar_catalogo") {
        std::string extra;

        if (stream >> extra) {
            send_system_message(client_id, "Uso: /consultar_catalogo");
            return;
        }

        auto catalog = game->get_merchant_catalog(client_id);

        if (!catalog) {
            send_system_message(client_id, "No estas interactuando con ningun comerciante");
            return;
        }

        send_system_message(client_id, *catalog);
        return;
    }

    if (command == "/comprar" || command == "/vender") {
        std::string product;
        std::string extra;
        int quantity = 0;

        if (!(stream >> product >> quantity) || quantity <= 0 ||
            (stream >> extra)) {
        send_system_message(
            client_id,
            "Use: /comprar producto cantidad o /vender producto cantidad");
        return;
        }

        auto merchant = game->get_active_merchant(client_id);

        if (!merchant) {
            send_system_message(client_id, "You have not selected any merchant");
            return;
        }

        bool success;

        if (command == "/comprar") {
            success = game->buy_item(client_id, *merchant, product, quantity);
        } else {
            success = game->sell_item(client_id, *merchant, product, quantity);
        }

        if (!success) {
            send_system_message(client_id, "The transaction failed");
            return;
        }

        if (command == "/comprar") {
            send_system_message(client_id, "buy succed");
        } else {
            send_system_message(client_id, "sell succed");
        }

        send_state();
        return;
    }

    send_system_message(client_id, "Unknown command");
}

bool GameManager::handle_bundle_cheat(int client_id, std::istringstream& stream) {
    std::string name;
    std::string extra;

    if (!(stream >> name) || (stream >> extra)) {
        return false;
    }

    if (name == "cultivos") {
        return game->cheat_bundle(client_id, BundleType::CROPS);
    }

    if (name == "metales") {
        return game->cheat_bundle(client_id, BundleType::METALS);
    }

    if (name == "animales") {
        return game->cheat_bundle(client_id, BundleType::ANIMALS);
    }

    if (name == "pelea") {
        return game->cheat_bundle(client_id, BundleType::FIGHT);
    }

    if (name == "dinero") {
        return game->cheat_bundle(client_id, BundleType::MONEY);
    }

    return false;
}

void GameManager::handle_cheat(int client_id, std::istringstream& stream) {
    std::string cheat;
    std::string extra;

    if (!(stream >> cheat)) {
        send_system_message(client_id,
            "Uso: /cheat vida|energia|oro cantidad, "
            "/cheat cultivos|animales|bundles|nivel, /cheat bundle tipo");
        return;
    }

    bool success = false;

    if (cheat == "bundle") {
        success = handle_bundle_cheat(client_id, stream);

    } else if (cheat == "cultivos" || cheat == "animales" ||
               cheat == "bundles" || cheat == "nivel") {

        if (stream >> extra) {
            send_system_message(client_id, "Este cheat no recibe argumentos");
            return;
        }

        if (cheat == "cultivos") {
            success = game->cheat_crops(client_id);
        } else if (cheat == "animales") {
            success = game->cheat_animals(client_id);
        } else if (cheat == "nivel") {
            success = game->cheat_next_level(client_id);
        } else {
            success = game->cheat_bundles(client_id);
        }

    } else if (cheat == "vida" ||
               cheat == "energia" ||
               cheat == "oro") {

        int value = 0;

        if (!(stream >> value) || (stream >> extra)) {
            send_system_message(client_id,
                "Este cheat requiere una cantidad entera");
            return;
        }

        if (cheat == "vida") {
            success = game->cheat_health(client_id, value);

        } else if (cheat == "energia") {
            success = game->cheat_energy(client_id, value);

        } else {
            success = game->cheat_coins(client_id, value);
        }

    } else {
        send_system_message(client_id, "Cheat desconocido");
        return;
    }

    if (!success) {
        send_system_message(client_id, "No se pudo aplicar el cheat");
        return;
    }

    send_system_message(client_id, "Cheat aplicado");

    send_state();
}

void GameManager::send_chat(int client_id, const std::string &text) {
  std::string name;

  if (!game->player_name(client_id, name)) {
    return;
  }

  if (text.empty()) {
    return;
  }

  if (text[0] == '@') {
    send_chat_private(client_id, name, text);
    return;
  }

  if (text[0] == '/') {
    handle_command(client_id, text);
    return;
  }

  send_chat_global(name, text);
}

void GameManager::try_start_next_day() {
  if (!game->start_next_day_game()) {
    return;
  }

  try {
    GameSaveData data = game->get_save_data(game_code, game_name, owner_name,
                                            world_name, game->is_multiplayer());

    save_disc.save(data);

  } catch (const std::exception &e) {
    for (int id : game->player_ids()) {
      send_system_message(id, "Error al guardar la partida");
    }
  }
  send_state();
}

void GameManager::confirm_next_day(int client_id) {
  if (!game->confirm_next_day(client_id)) {
    return;
  }
  try_start_next_day();
}

void GameManager::select_slot(int client_id, int slot_index) {
  if (game->select_slot(client_id, slot_index)) {
    send_state();
  }
}

void GameManager::enable_multiplayer(int client_id) {
  bool enabled = game->enable_multiplayer();

  ServerMessage msg{};
  msg.type = MessageType::MULTIPLAYER_ENABLED;
  msg.game_code = game_code;

  registry.send(client_id, msg);

  if (enabled) {
    send_state();
  }
}

void GameManager::send_merchant_greeting(int client_id, MerchantType merchant) {

    std::string name;

    switch (merchant) {
        case MerchantType::PIERRE:
            name = "Pierre";
            break;

        case MerchantType::ROBIN:
            name = "Robin";
            break;

        case MerchantType::MARNIE:
            name = "Marnie";
            break;

        case MerchantType::CLINT:
            name = "Clint";
            break;

        default:
            return;
    }

    ServerMessage message{};
    message.type = MessageType::CHAT_MESSAGE;
    message.chat.kind = ChatKind::NPC;
    message.chat.sender = name;
    message.chat.text =
        "Hello! Commands: /consultar_catalogo, "
        "/comprar producto cantidad, /vender producto cantidad";

    registry.send(client_id, message);
}

void GameManager::close_chest(int client_id) {
  if (game->close_chest(client_id)) {
    send_state();
  }
}

void GameManager::deposit_item(int client_id, int slot_index, RemoveMode mode) {

  if (game->deposit_item(client_id, slot_index, mode)) {
    send_state();
  } else {
    send_system_message(client_id, "Cannot deposit item");
  }
}

void GameManager::withdraw_item(int client_id, int slot_index,
                                RemoveMode mode) {

    if (game->withdraw_item(client_id, slot_index, mode)) {
        send_state();
    } else {
        send_system_message(client_id, "Cannot withdraw item");
    }
}

void GameManager::close_bundle(int client_id) {
    if (game->close_bundle(client_id)) {
        send_state();
    }
}

void GameManager::donate_item(int client_id, int slot_index) {
    if (game->donate_item(client_id, slot_index)) {
        send_state();
    } else {
        send_system_message(client_id, "Cannot donate this item");
    }
}

void GameManager::donate_money(int client_id, int quantity) {
    if (game->donate_money(client_id, quantity)) {
        send_state();
    } else {
        send_system_message(client_id, "Cannot donate money");
    }
}

void GameManager::interact(int client_id, int x, int y) {
    const auto result = game->interact(client_id, x, y);

    if (!result.success) {
        if (result.error) {
            send_system_message(client_id, result.error);
        }

        return;
    }

    if (result.merchant) {
        send_merchant_greeting(client_id, *result.merchant);
        return;
    }

    if (result.message) {
        send_system_message(client_id, *result.message);
    }

    send_state();
}

std::string GameManager::bundle_name(BundleType type) const {
    switch (type) {
        case BundleType::CROPS:
            return "Crops";

        case BundleType::METALS:
            return "Metals";

        case BundleType::ANIMALS:
            return "Animals";

        case BundleType::FIGHT:
            return "Fight";

        case BundleType::MONEY:
            return "Money";

        default:
            return "Unknown";
    }
}

void GameManager::send_system_message_global(const std::string& text) {

    for (int id : game->player_ids()) {
        send_system_message(id, text);
    }
}

void GameManager::notify_completed_bundles() {
    const auto bundles = game->take_completed_bundles();

    for (BundleType type : bundles) {
        send_system_message_global(
            "Congratulations! " +
            bundle_name(type) +
            " bundle completed!"
        );
    }
}

// Delega en Game la resolucion del regalo pendiente.
// Notifica al receptor mediante un mensaje del sistema si el regalo
// fue aceptado, rechazado o si no pudo completarse.
// Finalmente envia el estado actualizado a todos los jugadores
// conectados a la partida.
void GameManager::respond_gift(int client_id, int gift_id, bool accepted) {
    if (!game->respond_gift(client_id, gift_id, accepted)) {

        send_system_message(client_id, "Cannot complete gift");

    } else if (accepted) {

        send_system_message(client_id, "Gift received");

    } else {

        send_system_message(client_id, "Gift rejected");
    }

    send_state();
}