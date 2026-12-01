#ifndef WORLD_CATALOG_H
#define WORLD_CATALOG_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "../common_src/world.h"

class WorldCatalog {
private:
    std::mutex mtx;
    std::map<std::string, std::shared_ptr<const World>> worlds;

public:
    std::shared_ptr<const World> get(const std::string& name);
    std::vector<std::string> list_maps();
};

#endif
