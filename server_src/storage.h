
#ifndef STORAGE_H
#define STORAGE_H

#include <optional>
#include <vector>

#include "../common_src/item_types.h"
#include "item.h"
#include "stack.h"

class Storage {
private:
    //un casillero puede estar ocupado o vacio, por eso el optional
    //de esta manera mantenemos los indices y no se reordena todo
    std::vector<std::optional<Stack>> stacks;

    int quantity_to_remove(int current, RemoveMode mode); 

public:
    explicit Storage(int capacity);

    //distribuye objetos de la manera mas eficiente posible
    int add_item(const Item& item, int quantity);
    bool can_add_item(const Item& item, int quantity) const;
    //coloca en casillero especifico, util para persistencia
    bool place_item(int index, const Item& item, int quantity);

    std::optional<Stack> remove_item(int index, RemoveMode mode);

    //los dos principalmente para el comercio
    bool remove_quantity(const Item& item, int quantity);
    int count_item(const Item& item) const;

    const std::vector<std::optional<Stack>>& get_stacks() const;
    
    //puede transferir objetos a cualquier otro storage
    bool transfer_item(Storage& destination, int slot_index, RemoveMode mode);
};

#endif