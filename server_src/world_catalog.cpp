#include "world_catalog.h"

#include <filesystem>
#include <stdexcept>
#include "world_loader.h"
#include "../common_src/paths.h"

static const std::filesystem::path MAPS_DIRECTORY = MAPS_DIR;

WorldCatalog::WorldCatalog():
        builders{} {}

std::shared_ptr<const World> WorldCatalog::get(const std::string& name) {
    std::lock_guard<std::mutex> lock(mtx);
    std::string canonical = name;
    if (name == "por_defecto") {
        canonical = "map_1";
    }
    if (canonical.empty() || canonical == "." || canonical == ".." ||
        canonical.find('/') != std::string::npos ||
        canonical.find('\\') != std::string::npos ||
        canonical.find("..") != std::string::npos ||
        std::filesystem::path(canonical).is_absolute()) {
        throw std::invalid_argument("nombre de mapa invalido: " + name);
    }

    const auto existing = worlds.find(canonical);
    if (existing != worlds.end()) {
        return existing->second;
    }

    auto world = WorldLoader::load(canonical, MAPS_DIRECTORY);
    worlds.emplace(canonical, world);
    return world;
}

/*
directory_iterator(): recorre los archivos de una carpeta.
path(): obtiene la ruta del archivo.
extension(): obtiene su extensión.
stem(): obtiene su nombre sin la extensión.
string(): convierte la ruta en un string.
*/
std::vector<std::string> WorldCatalog::list_maps() {
    std::vector<std::string> maps;

    for (const auto& entry : std::filesystem::directory_iterator(MAPS_DIRECTORY)) {
        if (entry.path().extension() == ".toml") {
            maps.push_back(entry.path().stem().string());
        }
    }

    return maps;
}