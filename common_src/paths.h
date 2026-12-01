#ifndef PATHS_H
#define PATHS_H

#include <cstdlib>
#include <string>

const std::string APP_FOLDER = "stardew_valley_tp";
const std::string HOME_DIR = std::getenv("HOME") ? std::getenv("HOME") : ".";

const std::string SHARE_DIR = HOME_DIR + "/.local/share/" + APP_FOLDER;
const std::string DATA_DIR = SHARE_DIR + "/data";
const std::string MAPS_DIR = SHARE_DIR + "/maps";
const std::string SAVES_DIR = SHARE_DIR + "/saves";
const std::string CONFIG_DIR = HOME_DIR + "/.config/" + APP_FOLDER;

#endif
