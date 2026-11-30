#ifndef GIFT_H
#define GIFT_H

#include <string>

#include "stack.h"

// Representa una oferta de regalo pendiente de aceptacion.
// No almacena al receptor porque se guarda dentro del Player
// que recibe la oferta.
struct Gift {
    int id;              // Identificador unico de la oferta
    std::string sender;  // Nombre del emisor
    int slot_index;      // Slot original del objeto ofrecido
    Stack stack;         // Copia del stack al momento de ofrecerlo
};
#endif