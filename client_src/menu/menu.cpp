#include "menu.h"

#include <QApplication>
#include <QDir>
#include "mainwindow.h"
#include "../../common_src/character_appearance.h"
#include "../common_src/paths.h"

Menu::Menu(ClientProtocol& protocol, Queue<ServerMessage>& responses) : protocol(protocol), responses(responses),
    sender(commands, protocol) 
    {}


bool Menu::run(int argc, char* argv[]){
    sender.start();

    return main_menu(argc, argv);
}

bool Menu::main_menu(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QDir::addSearchPath("menu", QString::fromStdString(DATA_DIR) + "/menu");

    MainWindow menu(responses, commands);
    menu.show();

    app.exec();

    return menu.has_exited();
}

void Menu::stop(){
    commands.close();
    sender.stop();
}

Menu::~Menu(){
    stop();
    sender.join();
}