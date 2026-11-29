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

void AttackAction::execute(GameActionHandler& handler) const {
    handler.attack_player(get_client_id());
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

InteractMerchantAction::InteractMerchantAction(MerchantType merchant):
        merchant(merchant) {}

void InteractMerchantAction::execute(GameActionHandler& handler) const {
    handler.interact_merchant(get_client_id(), merchant);
}

TillSoilAction::TillSoilAction(int x, int y): x(x), y(y) {}

void TillSoilAction::execute(GameActionHandler& handler) const {
    handler.till_soil(get_client_id(), x, y);
}

PlantSeedAction::PlantSeedAction(int x, int y): x(x), y(y) {}

void PlantSeedAction::execute(GameActionHandler& handler) const {
    handler.plant_seed(get_client_id(), x, y);
}

WaterCropAction::WaterCropAction(int x, int y): x(x), y(y) {}

void WaterCropAction::execute(GameActionHandler& handler) const {
    handler.water_crop(get_client_id(), x, y);
}

HarvestCropAction::HarvestCropAction(int x, int y): x(x), y(y) {}

void HarvestCropAction::execute(GameActionHandler& handler) const {
    handler.harvest_crop(get_client_id(), x, y);
}

PlaceObjectAction::PlaceObjectAction(int x, int y):
    x(x), y(y) {}

void PlaceObjectAction::execute(GameActionHandler& handler) const {
    handler.place_object(get_client_id(), x, y);
}

OpenChestAction::OpenChestAction(int x, int y):
    x(x), y(y) {}

void OpenChestAction::execute(GameActionHandler& handler) const {
    handler.open_chest(get_client_id(), x, y);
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

CollectAnimalProductAction::CollectAnimalProductAction(
        int animal_id):
        animal_id(animal_id) {}

void CollectAnimalProductAction::execute(
        GameActionHandler& handler) const {

    handler.collect_animal_product(get_client_id(), animal_id);
}

OpenBundleAction::OpenBundleAction(int x, int y):
    x(x), y(y) {}

void OpenBundleAction::execute(GameActionHandler& handler) const {
    handler.open_bundle(get_client_id(), x, y);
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