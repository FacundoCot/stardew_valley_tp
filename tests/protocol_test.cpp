#include <gtest/gtest.h>
#include <memory>

#include "common_src/socket.h"
#include "common_src/messages.h"
#include "client_src/client_protocol.h"
#include "server_src/server_protocol.h"

// Clase auxiliar que prepara una conexion TCP real
// entre el protocolo del cliente y el del servidor.
//
// GoogleTest crea una instancia nueva de esta clase
// antes de ejecutar cada test.
// Para poder utilizarla en los tests tiene que heredar
// de testing::Test
class ProtocolTest : public testing::Test {
protected:
    // Socket encargado de escuchar conexiones entrantes.
    Socket listener;

    // Protocolo del cliente, que contiene su propio socket.
    ClientProtocol client;

    // Socket que representa la conexion aceptada.
    Socket server_socket;

    // Protocolo del servidor, que utiliza server_socket
    // por referencia.
    ServerProtocol server;

    ProtocolTest() :
        // Primero pongo al servidor a escuchar conexiones.
        listener("39091"),

        // Creo un socket que se conecta al listener
        // y le transfiero su propiedad al ClientProtocol.
        client(Socket("127.0.0.1", "39091")),

        // Acepto la conexion que realizo el cliente,
        // de la misma forma que hacemos en el Acceptor.
        server_socket(listener.accept()),

        // Creo el protocolo del servidor utilizando
        // el socket de la conexion aceptada.
        server(server_socket) { }
};

// Verifico que el cliente reciba correctamente
// el codigo de la partida creada por el servidor.
TEST_F(ProtocolTest, GameCreated) {

    // Creo el mensaje que quiero enviar.
    ServerMessage msg{};
    msg.type = MessageType::GAME_CREATED;
    msg.game_code = "ABC123";

    // El servidor serializa y envia el mensaje.
    server.send_message(msg);

    // El cliente recibe y deserializa el mensaje.
    ServerMessage received = client.rcv_from_server();

    // Verifico que el tipo de mensaje sea correcto.
    EXPECT_EQ(received.type, msg.type);
    // Verifico que el codigo recibido sea el enviado.
    EXPECT_EQ(received.game_code, msg.game_code);
}

// Verifico que el servidor reciba correctamente
// una solicitud de creacion de partida.
TEST_F(ProtocolTest, CreateGame) {

    // Creo el mensaje que enviaria el cliente.
    ClientMessage msg{};
    msg.type = ActionType::CREATE_GAME;
    msg.game_name = "Mi granja";
    msg.world_name = "water";

    // Configuro la apariencia del personaje.
    msg.appearance.body = 1;
    msg.appearance.hair = 3;
    msg.appearance.shirt = 5;
    msg.appearance.pants = 2;
    msg.appearance.hat = 4;
    msg.appearance.hair_color = 6;
    msg.appearance.pants_color = 7;

    // El cliente serializa y envia el mensaje.
    client.send_to_server(msg);

    // El servidor recibe y deserializa la solicitud.
    MenuRequest received = server.recv_menu_request();

    // Verifico el tipo de solicitud.
    EXPECT_EQ(received.type, msg.type);

    // Verifico el nombre de la partida y del mapa.
    EXPECT_EQ(received.game_name, msg.game_name);
    EXPECT_EQ(received.world_name, msg.world_name);

    // Verifico la apariencia del personaje.
    EXPECT_EQ(received.appearance.body, msg.appearance.body);
    EXPECT_EQ(received.appearance.hair, msg.appearance.hair);
    EXPECT_EQ(received.appearance.shirt, msg.appearance.shirt);
    EXPECT_EQ(received.appearance.pants, msg.appearance.pants);
    EXPECT_EQ(received.appearance.hat, msg.appearance.hat);
    EXPECT_EQ(received.appearance.hair_color, msg.appearance.hair_color);
    EXPECT_EQ(received.appearance.pants_color, msg.appearance.pants_color);
}

// Verifico que el servidor reciba correctamente
// una solicitud para unirse a una partida.
TEST_F(ProtocolTest, JoinGame) {

    // Creo el mensaje que enviaria el cliente.
    ClientMessage msg{};
    msg.type = ActionType::JOIN_GAME;
    msg.game_code = "ABC123";

    // Configuro la apariencia del personaje.
    msg.appearance.body = 2;
    msg.appearance.hair = 4;
    msg.appearance.shirt = 6;
    msg.appearance.pants = 3;
    msg.appearance.hat = 5;
    msg.appearance.hair_color = 7;
    msg.appearance.pants_color = 8;

    // El cliente serializa y envia la solicitud.
    client.send_to_server(msg);

    // El servidor recibe y deserializa la solicitud.
    MenuRequest received = server.recv_menu_request();

    // Verifico el tipo de solicitud y el codigo.
    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.game_code, msg.game_code);

    // Verifico la apariencia recibida.
    EXPECT_EQ(received.appearance.body, msg.appearance.body);
    EXPECT_EQ(received.appearance.hair, msg.appearance.hair);
    EXPECT_EQ(received.appearance.shirt, msg.appearance.shirt);
    EXPECT_EQ(received.appearance.pants, msg.appearance.pants);
    EXPECT_EQ(received.appearance.hat, msg.appearance.hat);
    EXPECT_EQ(received.appearance.hair_color, msg.appearance.hair_color);
    EXPECT_EQ(received.appearance.pants_color, msg.appearance.pants_color);
}

// Verifico que el servidor envie correctamente
// la confirmacion de ingreso a una partida.
TEST_F(ProtocolTest, GameJoined) {
    // Creo el mensaje que enviaria el servidor.
    ServerMessage msg{};
    msg.type = MessageType::GAME_JOINED;
    msg.game_code = "XYZ789";

    // El servidor serializa y envia el mensaje.
    server.send_message(msg);

    // El cliente recibe y deserializa el mensaje.
    ServerMessage received = client.rcv_from_server();

    // Verifico el tipo de mensaje y el codigo recibido.
    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.game_code, msg.game_code);
}

// Verifico que el servidor envie correctamente
// la confirmacion de activacion del multijugador.
TEST_F(ProtocolTest, MultiplayerEnabled) {
    ServerMessage msg{};
    msg.type = MessageType::MULTIPLAYER_ENABLED;
    msg.game_code = "ABC456";

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.game_code, msg.game_code);
}

// Verifico que el servidor reciba correctamente el nombre del jugador.
TEST_F(ProtocolTest, Username) {
    ClientMessage msg{};
    msg.type = ActionType::USERNAME;
    msg.player_name = "Facundo";

    client.send_to_server(msg);

    MenuRequest received = server.recv_menu_request();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.player_name, msg.player_name);
}

// Verifico que el servidor envie correctamente la lista de mapas.
TEST_F(ProtocolTest, MapsList) {
    ServerMessage msg{};
    msg.type = MessageType::MAPS_LIST;
    msg.maps = {"por_defecto", "water", "forest"};

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.maps, msg.maps);
}

// Verifico que el servidor envie correctamente la lista de partidas.
TEST_F(ProtocolTest, GamesList) {
    ServerMessage msg{};
    msg.type = MessageType::GAMES_LIST;

    GameInfoForMenu game1{};
    game1.game_code = "ABC123";
    game1.game_name = "Granja uno";
    game1.owner_name = "Pedro";
    game1.multiplayer = true;
    game1.player_name = "Juan";
    game1.appearance.hair = 3;

    GameInfoForMenu game2{};
    game2.game_code = "XYZ789";
    game2.game_name = "Granja dos";
    game2.owner_name = "Juan";
    game2.multiplayer = false;
    game2.player_name = "Juan";
    game2.appearance.hair = 5;

    msg.games.push_back(game1);
    msg.games.push_back(game2);

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    ASSERT_EQ(received.games.size(), msg.games.size());

    for (size_t i = 0; i < msg.games.size(); i++) {
        EXPECT_EQ(received.games[i].game_code, msg.games[i].game_code);
        EXPECT_EQ(received.games[i].game_name, msg.games[i].game_name);
        EXPECT_EQ(received.games[i].owner_name, msg.games[i].owner_name);
        EXPECT_EQ(received.games[i].multiplayer, msg.games[i].multiplayer);
        EXPECT_EQ(received.games[i].player_name, msg.games[i].player_name);
        EXPECT_EQ(received.games[i].appearance.hair, msg.games[i].appearance.hair);
    }
}

// Verifico que el servidor pueda enviar una lista de partidas vacia.
TEST_F(ProtocolTest, EmptyGamesList) {
    ServerMessage msg{};
    msg.type = MessageType::GAMES_LIST;

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_TRUE(received.games.empty());
}

// Verifico que el servidor reciba una accion de movimiento.
TEST_F(ProtocolTest, Move) {
    ClientMessage msg{};
    msg.type = ActionType::MOVE;
    msg.direction = Direction::RIGHT;

    client.send_to_server(msg);

    auto action = server.recv_action();
    // Intento convertir la accion recibida a MoveAction
    // si no es de ese tipo, devuelve nullptr.
    auto move = std::dynamic_pointer_cast<MoveAction>(action);

    ASSERT_NE(move, nullptr);
}

// Verifico que el servidor reciba correctamente una accion de interaccion.
TEST_F(ProtocolTest, Interact) {
    ClientMessage msg{};
    msg.type = ActionType::INTERACT;
    msg.target_cell_x = 10;
    msg.target_cell_y = 15;

    client.send_to_server(msg);

    auto action = server.recv_action();

    // Compruebo que la accion recibida sea de tipo InteractAction.
    auto interact = std::dynamic_pointer_cast<InteractAction>(action);

    ASSERT_NE(interact, nullptr);
}

// Verifico que el servidor reciba una seleccion de slot.
TEST_F(ProtocolTest, SelectSlot) {
    ClientMessage msg{};
    msg.type = ActionType::SELECT_SLOT;
    msg.slot_index = 5;

    client.send_to_server(msg);

    auto action = server.recv_action();

    // Compruebo el tipo de accion recibida.
    auto select = std::dynamic_pointer_cast<SelectSlotAction>(action);

    ASSERT_NE(select, nullptr);
}

// Verifico que el servidor envie correctamente un mensaje de chat.
TEST_F(ProtocolTest, ChatMessage) {
    ServerMessage msg{};
    msg.type = MessageType::CHAT_MESSAGE;
    msg.chat.kind = ChatKind::PUBLIC;
    msg.chat.sender = "Pedro";
    msg.chat.text = "Hola a todos";

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.chat.kind, msg.chat.kind);
    EXPECT_EQ(received.chat.sender, msg.chat.sender);
    EXPECT_EQ(received.chat.text, msg.chat.text);
}

// Verifico que el servidor envie correctamente el estado de la partida.
TEST_F(ProtocolTest, GameState) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;
    msg.zone = {ZoneId::Kind::CAVE_LEVEL, 2};

    // Estado del jugador.
    msg.self_player = PlayerState{
        "Pedro",
        10.5f, 15.25f,
        80, 100,
        60, 100,
        false,
        CharacterAppearance{},
        Direction::RIGHT
    };

    // Inventario.
    msg.inventory.coins = 70000;
    msg.inventory.selected_slot = 3;

    msg.inventory.slot_vector.push_back({
        3, ItemType::GOLD, Quality::GOOD, 5
    });

    // Horario.
    msg.time = {2, 8, 30, false};

    // Enemigos.
    msg.enemies.push_back({
        EnemyKind::SKELETON,
        3.5f, 4.5f,
        20, 30,
        EnemyVariant::NONE,
        false
    });

    msg.enemies.push_back({
        EnemyKind::ORC,
        6.5f, 7.5f,
        50, 60,
        EnemyVariant::NONE,
        true
    });

    msg.multiplayer_enabled = true;

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);
    EXPECT_EQ(received.zone, msg.zone);

    // Verifico el estado del jugador.
    EXPECT_EQ(received.self_player.player_name, msg.self_player.player_name);
    EXPECT_FLOAT_EQ(received.self_player.x, msg.self_player.x);
    EXPECT_FLOAT_EQ(received.self_player.y, msg.self_player.y);
    EXPECT_EQ(received.self_player.health, msg.self_player.health);
    EXPECT_EQ(received.self_player.max_health, msg.self_player.max_health);
    EXPECT_EQ(received.self_player.energy, msg.self_player.energy);
    EXPECT_EQ(received.self_player.max_energy, msg.self_player.max_energy);
    EXPECT_EQ(received.self_player.unconscious, msg.self_player.unconscious);
    EXPECT_EQ(received.self_player.facing, msg.self_player.facing);

    // Verifico el inventario.
    EXPECT_EQ(received.inventory.coins, msg.inventory.coins);
    EXPECT_EQ(received.inventory.selected_slot, msg.inventory.selected_slot);

    ASSERT_EQ(received.inventory.slot_vector.size(), 1);

    EXPECT_EQ(received.inventory.slot_vector[0].index, 3);
    EXPECT_EQ(received.inventory.slot_vector[0].type, ItemType::GOLD);
    EXPECT_EQ(received.inventory.slot_vector[0].quality, Quality::GOOD);
    EXPECT_EQ(received.inventory.slot_vector[0].quantity, 5);

    // Verifico el horario.
    EXPECT_EQ(received.time.day, msg.time.day);
    EXPECT_EQ(received.time.hour, msg.time.hour);
    EXPECT_EQ(received.time.minute, msg.time.minute);
    EXPECT_EQ(received.time.finished, msg.time.finished);

    // Verifico los enemigos.
    ASSERT_EQ(received.enemies.size(), msg.enemies.size());

    for (size_t i = 0; i < msg.enemies.size(); i++) {
        EXPECT_EQ(received.enemies[i].kind, msg.enemies[i].kind);
        EXPECT_FLOAT_EQ(received.enemies[i].x, msg.enemies[i].x);
        EXPECT_FLOAT_EQ(received.enemies[i].y, msg.enemies[i].y);
        EXPECT_EQ(received.enemies[i].health, msg.enemies[i].health);
        EXPECT_EQ(received.enemies[i].max_health, msg.enemies[i].max_health);
        EXPECT_EQ(received.enemies[i].variant, msg.enemies[i].variant);
        EXPECT_EQ(received.enemies[i].frenzy, msg.enemies[i].frenzy);
    }

    EXPECT_EQ(received.multiplayer_enabled, msg.multiplayer_enabled);
}

// Verifico que el servidor envie correctamente un regalo pendiente.
TEST_F(ProtocolTest, GameStateGift) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;

    msg.pending_gift = GiftState{
        300,
        "Pedro",
        ItemType::POTATO,
        Quality::GOOD,
        5
    };

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);

    //si no tiene valor que corte
    ASSERT_TRUE(received.pending_gift.has_value());

    EXPECT_EQ(received.pending_gift->id, 300);
    EXPECT_EQ(received.pending_gift->sender, "Pedro");
    EXPECT_EQ(received.pending_gift->type, ItemType::POTATO);
    EXPECT_EQ(received.pending_gift->quality, Quality::GOOD);
    EXPECT_EQ(received.pending_gift->quantity, 5);
}

// Verifico que se reciban correctamente los cultivos y animales.
TEST_F(ProtocolTest, GameStateFarm) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;
    msg.zone = ZoneId::FARM_ZONE;

    msg.farm_plots.push_back({
        10, 15, true, ItemType::POTATO, 1, 3, true, false
    });

    msg.animals.push_back({
        300, AnimalType::COW, 12, 18, true
    });

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);

    ASSERT_EQ(received.farm_plots.size(), 1);

    const auto& plot = received.farm_plots[0];

    EXPECT_EQ(plot.cell_x, 10);
    EXPECT_EQ(plot.cell_y, 15);
    EXPECT_TRUE(plot.has_crop);
    EXPECT_EQ(plot.crop_type, ItemType::POTATO);
    EXPECT_EQ(plot.days_grown, 1);
    EXPECT_EQ(plot.growth_days, 3);
    EXPECT_TRUE(plot.needs_water);
    EXPECT_FALSE(plot.ready_to_harvest);

    ASSERT_EQ(received.animals.size(), 1);

    const auto& animal = received.animals[0];

    EXPECT_EQ(animal.id, 300);
    EXPECT_EQ(animal.type, AnimalType::COW);
    EXPECT_EQ(animal.cell_x, 12);
    EXPECT_EQ(animal.cell_y, 18);
    EXPECT_TRUE(animal.has_product);
}

// Verifico los objetos colocados y el contenido de un cofre.
TEST_F(ProtocolTest, GameStateChest) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;
    msg.zone = ZoneId::HOUSE_ZONE;

    msg.placed_objects.push_back({
        10, 15, ItemType::CHEST
    });

    msg.open_chest = ChestState{
        10, 15,
        {{3, ItemType::GOLD, Quality::GOOD, 5}}
    };

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);

    ASSERT_EQ(received.placed_objects.size(), 1);

    EXPECT_EQ(received.placed_objects[0].cell_x, 10);
    EXPECT_EQ(received.placed_objects[0].cell_y, 15);
    EXPECT_EQ(received.placed_objects[0].type, ItemType::CHEST);

    ASSERT_TRUE(received.open_chest.has_value());

    EXPECT_EQ(received.open_chest->cell_x, 10);
    EXPECT_EQ(received.open_chest->cell_y, 15);

    ASSERT_EQ(received.open_chest->slot_vector.size(), 1);

    const auto& slot = received.open_chest->slot_vector[0];

    EXPECT_EQ(slot.index, 3);
    EXPECT_EQ(slot.type, ItemType::GOLD);
    EXPECT_EQ(slot.quality, Quality::GOOD);
    EXPECT_EQ(slot.quantity, 5);
}

// Verifico el estado de un bundle del centro comunitario.
TEST_F(ProtocolTest, GameStateBundle) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;
    msg.zone = ZoneId::COMMUNITY_CENTER_ZONE;

    BundleState bundle{};
    bundle.type = BundleType::CROPS;
    bundle.completed = false;

    bundle.items.push_back({
        ItemType::STRAWBERRY, 10, 5
    });

    msg.open_bundle = bundle;

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);

    ASSERT_TRUE(received.open_bundle.has_value());

    EXPECT_EQ(received.open_bundle->type, BundleType::CROPS);
    EXPECT_FALSE(received.open_bundle->completed);

    ASSERT_EQ(received.open_bundle->items.size(), 1);

    const auto& item = received.open_bundle->items[0];

    EXPECT_EQ(item.type, ItemType::STRAWBERRY);
    EXPECT_EQ(item.required, 10);
    EXPECT_EQ(item.donated, 5);
}

// Verifico que se reciban correctamente los proyectiles.
TEST_F(ProtocolTest, GameStateCombat) {
    ServerMessage msg{};
    msg.type = MessageType::GAME_STATE;

    msg.projectiles.push_back({
        EnemyVariant::BLUE_FLAME, 5.5f, 8.25f
    });

    server.send_message(msg);

    ServerMessage received = client.rcv_from_server();

    EXPECT_EQ(received.type, msg.type);

    ASSERT_EQ(received.projectiles.size(), 1);

    const auto& projectile = received.projectiles[0];

    EXPECT_EQ(projectile.variant, EnemyVariant::BLUE_FLAME);
    EXPECT_FLOAT_EQ(projectile.x, 5.5f);
    EXPECT_FLOAT_EQ(projectile.y, 8.25f);
}