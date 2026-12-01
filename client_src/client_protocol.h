#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <string>

#include "../common_src/messages.h"
#include "../common_src/socket.h"

class ClientProtocol {
private:
  Socket skt;

  std::string serialize(const ClientMessage &msg_to_server);
  std::string serialize_create_game(const ClientMessage &msg_to_server);
  std::string serialize_join_game(const ClientMessage &msg_to_server);
  std::string serialize_move(const ClientMessage &msg_to_server);
  std::string serialize_disconnect(const ClientMessage &msg_to_server);
  std::string serialize_confirm_day(const ClientMessage &msg_to_server);
  std::string serialize_select_slot(const ClientMessage &msg_to_server);
  std::string serialize_username(const ClientMessage &msg_to_server);
  std::string serialize_chat(const ClientMessage &msg_to_server);
  std::string serialize_cell_action(const ClientMessage &msg_to_server);
  std::string serialize_chest_transfer(const ClientMessage &msg_to_server);
  std::string serialize_donate_money(const ClientMessage& msg_to_server);
  std::string serialize_respond_gift(const ClientMessage& msg);

  void append_u16_t(std::string& buffer, uint16_t appearance_item);
  void serialize_appearance(const ClientMessage& msg_to_server, std::string& buffer);
  std::string rcv_string();
  CharacterAppearance rcv_appearance();
  PlayerState rcv_player_state();
  ZoneId rcv_zone_id();
  void rcv_projectiles(ServerMessage &msg);
  void rcv_plot(ServerMessage &msg);
  void rcv_chat_message(ServerMessage &msg);
  void rcv_placed_objects(ServerMessage &msg);
  void rcv_chest_state(ServerMessage &msg);
  void rcv_bundle_state(ServerMessage& response);
  void rcv_bundle_items(BundleState& bundle);
  void rcv_fight_bundle(FightBundleState& fight);
  void rcv_money_bundle(BundleState& bundle);
  void rcv_animals(ServerMessage& response);
  void rcv_gift_state(ServerMessage& response);
  void rcv_games_list(ServerMessage& response);
  void rcv_maps_list(ServerMessage& response);
  void rcv_depleted_ores(ServerMessage& response);

  void recv_or_throw(void *data, unsigned int size);

public:
  explicit ClientProtocol(Socket &&skt_rcv);

  void send_to_server(const ClientMessage &msg_to_server);
  ServerMessage rcv_from_server();
  void rcv_inventory(ServerMessage &msg);
  void rcv_time_state(ServerMessage &msg);
  void rcv_world_info(ServerMessage &response);
  void shutdown();
};

#endif
