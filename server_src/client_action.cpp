#include "client_action.h"

#include <utility>

#include "game_action_handler.h"
/*
CreateGameAction::CreateGameAction(std::string game_name,
                                   std::string player_name)
    : game_name(std::move(game_name)), player_name(std::move(player_name)) {}

void CreateGameAction::execute(GameActionHandler &handler) const {
  handler.create_game(get_client_id(), game_name, player_name);
}

JoinGameAction::JoinGameAction(std::string game_code, std::string player_name)
    : game_code(std::move(game_code)), player_name(std::move(player_name)) {}

void JoinGameAction::execute(GameActionHandler &handler) const {
  handler.join_game(get_client_id(), game_code, player_name);
}
*/
MoveAction::MoveAction(Direction direction): direction(direction) {}

void MoveAction::execute(GameActionHandler &handler) const {
  handler.move_player(get_client_id(), direction);
}


void JoinAction::execute(GameActionHandler& handler) const {
    handler.join_player(get_client_id());
}


void DisconnectAction::execute(GameActionHandler& handler) const {
    handler.disconnect_client(get_client_id());
}


ChatAction::ChatAction(std::string text): text(std::move(text)) {}

void ChatAction::execute(GameActionHandler& handler) const {
    handler.send_chat(get_client_id(), text);
}


void ConfirmNextDayAction::execute(GameActionHandler& handler) const {
    handler.confirm_next_day(get_client_id());
}


SelectSlotAction::SelectSlotAction(int slot_index): slot_index(slot_index) {}

void SelectSlotAction::execute(GameActionHandler& handler) const {
    handler.select_slot(get_client_id(), slot_index);
}


void EnableMultiplayerAction::execute(GameActionHandler& handler) const {
    handler.enable_multiplayer(get_client_id());
}


void CloseChestAction::execute(GameActionHandler& handler) const {
    handler.close_chest(get_client_id());
}


DepositItemAction::DepositItemAction(int slot_index, RemoveMode mode):
    slot_index(slot_index), mode(mode) {}

void DepositItemAction::execute(GameActionHandler& handler) const {
    handler.deposit_item(get_client_id(), slot_index, mode);
}


WithdrawItemAction::WithdrawItemAction(int slot_index, RemoveMode mode):
    slot_index(slot_index), mode(mode) {}

void WithdrawItemAction::execute(GameActionHandler& handler) const {
    handler.withdraw_item(get_client_id(), slot_index, mode);
}


void CloseBundleAction::execute(GameActionHandler& handler) const {
    handler.close_bundle(get_client_id());
}


DonateItemAction::DonateItemAction(int slot_index):
    slot_index(slot_index) {}

void DonateItemAction::execute(GameActionHandler& handler) const {
    handler.donate_item(get_client_id(), slot_index);
}


DonateMoneyAction::DonateMoneyAction(int quantity):
    quantity(quantity) {}

void DonateMoneyAction::execute(GameActionHandler& handler) const {
    handler.donate_money(get_client_id(), quantity);
}


InteractAction::InteractAction(int x, int y):
    x(x), y(y) {}

void InteractAction::execute(GameActionHandler& handler) const {
    handler.interact(get_client_id(), x, y);
}


RespondGiftAction::RespondGiftAction(int gift_id, bool accepted):
    gift_id(gift_id), accepted(accepted) {}

void RespondGiftAction::execute(GameActionHandler& handler) const {
    handler.respond_gift(get_client_id(), gift_id, accepted);
}