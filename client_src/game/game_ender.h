#ifndef GAME_ENDER_H
#define GAME_ENDER_H


#include "../../common_src/messages.h"
#include "visual.h"
#include "loader.h"
#include "audio_manager.h"

class GameEnder {

private:
Visual& visual;
Loader& loader;



bool has_ended = false;


public:

GameEnder(Visual& visual, Loader& loader);

void display_end_scene();
void update(const ServerMessage& response);
bool has_game_end();
};




#endif