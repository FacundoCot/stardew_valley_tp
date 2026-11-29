#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <string>

#include "../common_src/messages.h"

#include "client_registry.h"
#include "game.h"
#include "game_action_handler.h"
#include "save_disc.h"

class GameManager : public GameActionHandler {
private:
    ClientRegistry& registry;
    std::shared_ptr<Game> game;

    SaveDisc& save_disc;
    std::string game_code;
    std::string game_name;
    std::string owner_name;
    std::string world_name;
    bool multiplayer;

    void send_state();

    void send_chat_global(const std::string& name, const std::string& text);

    void send_chat_private(const int client_id, const std::string& sender, const std::string& text);

    void handle_command(const int client_id, const std::string& text);

    void send_system_message(int client_id, const std::string& text);

    void try_start_next_day();
    //centro comunitario
    void notify_completed_bundles();

    std::string bundle_name(BundleType type) const;

    void send_system_message_global(const std::string& text);
public:
    explicit GameManager(ClientRegistry& registry,
            std::shared_ptr<Game> game,
            SaveDisc& save_disc,
            const std::string& game_code,
            const std::string& game_name,
            const std::string& owner_name,
            const std::string& world_name,
            bool multiplayer);

    void move_player(int client_id, Direction direction) override;

    void join_player(int client_id) override;

    void attack_player(int client_id) override;

    void tick(float dt);

    void disconnect_client(int client_id) override;

    void send_chat(int client_id, const std::string& text) override;

    void confirm_next_day(int client_id) override;

    void select_slot(int client_id, int slot_index) override;

    void enable_multiplayer(int client_id) override;

    void interact_merchant(int client_id, MerchantType merchant) override;

    void till_soil(int client_id, int x, int y) override;

    void plant_seed(int client_id, int x, int y) override;

    void water_crop(int client_id, int x, int y) override;
    
    void harvest_crop(int client_id, int x, int y) override;

    void place_object(int client_id, int x, int y) override;

    void open_chest(int client_id, int x, int y) override;

    void close_chest(int client_id) override;

    void deposit_item(int client_id, int slot_index, RemoveMode mode) override;

    void withdraw_item(int client_id, int slot_index, RemoveMode mode) override;

    void collect_animal_product(int client_id, int animal_id) override;

    void open_bundle(int client_id, int x, int y) override;

    void close_bundle(int client_id) override;

    void donate_item(int client_id, int slot_index) override;

    void donate_money(int client_id, int quantity) override;
};

#endif