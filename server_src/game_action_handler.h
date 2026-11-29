
#ifndef GAME_ACTION_HANDLER_H
#define GAME_ACTION_HANDLER_H

#include <string>

#include "../common_src/messages.h"
#include "../common_src/merchant_pos.h"

class GameActionHandler {
    public:
        // virtual sirve para permitir el polimorfismo, es decir, 
        // que podamos llamar a un método de una clase base y que se 
        // ejecute la implementación de la clase hija correspondiente.

        // = 0 indica que es un método puro virtual 
        // que no tiene implementación en la clase base y que debe ser implementado en las clases hijas.
        virtual void move_player(int client_id,
                                Direction direction) = 0;

        virtual void join_player(int client_id) = 0;

        virtual void disconnect_client(int client_id) = 0;

        virtual void attack_player(int client_id) = 0;
        
        virtual void send_chat(int client_id, const std::string& text) = 0;

        virtual void confirm_next_day(int client_id) = 0;

        virtual void select_slot(int client_id, int slot_index) = 0;

        virtual void enable_multiplayer(int client_id) = 0;

        virtual void interact_merchant(int client_id, MerchantType merchant) = 0;

        virtual void till_soil(int client_id, int x, int y) = 0;

        virtual void plant_seed(int client_id, int x, int y) = 0;

        virtual void water_crop(int client_id, int x, int y) = 0;
        
        virtual void harvest_crop(int client_id, int x, int y) = 0;

        virtual void place_object(int client_id, int x, int y) = 0;

        virtual void open_chest(int client_id, int x, int y) = 0;

        virtual void close_chest(int client_id) = 0;

        virtual void deposit_item(int client_id, int slot_index, RemoveMode mode) = 0;

        virtual void withdraw_item(int client_id, int slot_index, RemoveMode mode) = 0;

        virtual void collect_animal_product(int client_id, int animal_id) = 0;

        virtual void open_bundle(int client_id, int x, int y) = 0;

        virtual void close_bundle(int client_id) = 0;

        virtual void donate_item(int client_id, int slot_index) = 0;

        virtual void donate_money(int client_id, int quantity) = 0;

        // Destructor virtual: asegura que al destruir un objeto mediante un puntero
        // a la clase padre, se ejecuten también los destructores de las clases hijas
        virtual ~GameActionHandler() = default;
};

#endif
