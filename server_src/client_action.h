#ifndef CLIENT_ACTION_H
#define CLIENT_ACTION_H

#include <string>

#include "../common_src/messages.h"
#include "../common_src/merchant_pos.h"

class GameActionHandler;

class ClientAction {
private:
  int client_id = -1;

protected:
  // protected para que las clases hijas puedan acceder a este metodo
  // ya que el client_id es privado y no queremos que sea publico para todas las
  // clases
  int get_client_id() const { return client_id; }

public:
  void set_client_id(int id) { client_id = id; }

  // virtual sirve para permitir el polimorfismo, es decir,
  // que podamos llamar a un método de una clase base y que se
  // ejecute la implementación de la clase hija correspondiente.

  // = 0 indica que es un método puro virtual, es decir,
  // que no tiene implementación en la clase base y que debe ser implementado en
  // las clases hijas.

  // ponemos el const para que no se pueda modificar el objeto al que apunta el
  // puntero,
  //  es decir, que no se pueda modificar el objeto desde la clase hija
  virtual void execute(GameActionHandler &handler) const = 0;

  // Destructor virtual: asegura que al destruir un objeto mediante un puntero
  // a la clase padre, se ejecuten también los destructores de las clases hijas.
  virtual ~ClientAction() = default;
};

/*
class CreateGameAction : public ClientAction {
private:
  std::string game_name;
  std::string player_name;

public:
  CreateGameAction(std::string game_name, std::string player_name);

  void execute(GameActionHandler &handler) const override;
};

class JoinGameAction : public ClientAction {
private:
  std::string game_code;
  std::string player_name;

public:
  JoinGameAction(std::string game_code, std::string player_name);

  void execute(GameActionHandler &handler) const override;
};
*/

class MoveAction : public ClientAction {
private:
  Direction direction;

public:
  explicit MoveAction(Direction direction);

  void execute(GameActionHandler &handler) const override;
};

class JoinAction : public ClientAction {
public:
    void execute(GameActionHandler& handler) const override;
};

class DisconnectAction : public ClientAction {
public:
  void execute(GameActionHandler &handler) const override;
};

class AttackAction : public ClientAction {
public:
    void execute(GameActionHandler& handler) const override;
};

class ChatAction : public ClientAction {
private:
    std::string text;

public:
    explicit ChatAction(std::string text);

    void execute(GameActionHandler& handler) const override;
};

class ConfirmNextDayAction : public ClientAction {
  public:
    void execute(GameActionHandler& handler) const override;
};

class SelectSlotAction : public ClientAction {
private:
    int slot_index;

public:
    explicit SelectSlotAction(int slot_index);

    void execute(GameActionHandler& handler) const override;
};

class EnableMultiplayerAction : public ClientAction {
public:
    void execute(GameActionHandler& handler) const override;
};

class InteractMerchantAction : public ClientAction {
private:
    MerchantType merchant;

public:
    explicit InteractMerchantAction(MerchantType merchant);

    void execute(GameActionHandler& handler) const override;
};


class TillSoilAction : public ClientAction {
private:
    int x;
    int y;

public:
    TillSoilAction(int x, int y);
    void execute(GameActionHandler& handler) const override;
};

class PlantSeedAction : public ClientAction {
private:
    int x;
    int y;

public:
    PlantSeedAction(int x, int y);
    void execute(GameActionHandler& handler) const override;
};

class WaterCropAction : public ClientAction {
private:
    int x;
    int y;

public:
    WaterCropAction(int x, int y);
    void execute(GameActionHandler& handler) const override;
};

class HarvestCropAction : public ClientAction {
private:
    int x;
    int y;

public:
    HarvestCropAction(int x, int y);
    void execute(GameActionHandler& handler) const override;
};

class PlaceObjectAction : public ClientAction {
private:
    int x;
    int y;

public:
    PlaceObjectAction(int x, int y);

    void execute(GameActionHandler& handler) const override;
};

class OpenChestAction : public ClientAction {
private:
    int x;
    int y;

public:
    OpenChestAction(int x, int y);

    void execute(GameActionHandler& handler) const override;
};

class CloseChestAction : public ClientAction {
public:
    void execute(GameActionHandler& handler) const override;
};

class DepositItemAction : public ClientAction {
private:
    int slot_index;
    RemoveMode mode;

public:
    DepositItemAction(int slot_index, RemoveMode mode);

    void execute(GameActionHandler& handler) const override;
};

class WithdrawItemAction : public ClientAction {
private:
    int slot_index;
    RemoveMode mode;

public:
    WithdrawItemAction(int slot_index, RemoveMode mode);

    void execute(GameActionHandler& handler) const override;
};

class CollectAnimalProductAction : public ClientAction {
private:
    int animal_id;

public:
    explicit CollectAnimalProductAction(int animal_id);

    void execute(GameActionHandler& handler) const override;
};

class OpenBundleAction : public ClientAction {
private:
    int x;
    int y;

public:
    OpenBundleAction(int x, int y);

    void execute(GameActionHandler& handler) const override;
};

class CloseBundleAction : public ClientAction {
public:
    void execute(GameActionHandler& handler) const override;
};

class DonateItemAction : public ClientAction {
private:
    int slot_index;

public:
    explicit DonateItemAction(int slot_index);

    void execute(GameActionHandler& handler) const override;
};

class DonateMoneyAction : public ClientAction {
private:
    int quantity;

public:
    explicit DonateMoneyAction(int quantity);

    void execute(GameActionHandler& handler) const override;
};
#endif
