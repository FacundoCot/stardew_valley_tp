
#include "game_config.h"

#include <cstdint>
#include <stdexcept>
#include <toml++/toml.hpp>


// usamos static para que la funcion solo sea visible dentro de este cpp
// data: el contenido del archivo TOML que ya fue parseado.
// section: la sección donde queremos buscar el valor.
// key: el nombre del parámetro que queremos leer.
// devuelve un int con el valor leido
static int read_positive_int(const toml::table& data,
                      const std::string& section,
                      const std::string& key) {
    //
    auto value = data[section][key].value<int>();

    if (!value || *value <= 0) {
        throw std::runtime_error(
            "Valor invalido en configuracion: " + section + "." + key);
    }
    // value devuelve un optional int, por lo tanto para devolver in int puro
    // usamos el *, asi devolvemos el valor es si del optional
    return *value;
}

static int read_mining_positive_int(const toml::table& data,
                                    const std::string& section,
                                    const std::string& key) {
    auto value = section.empty()
                     ? data["mineria"][key].value<int>()
                     : data["mineria"][section][key].value<int>();
    if (!value || *value <= 0) {
        const std::string path = section.empty()
                                     ? key
                                     : section + "." + key;
        throw std::runtime_error(
            "Valor invalido en configuracion: mineria." + path);
    }
    return *value;
}

static int read_mining_percentage(
        const toml::table& data, const std::string& section,
        const std::string& key) {
    auto value = data["mineria"][section][key].value<int>();
    if (!value || *value < 0 || *value > 100) {
        throw std::runtime_error(
            "Valor invalido en configuracion: mineria." + section + "." +
            key);
    }
    return *value;
}

static int read_animal_int(const toml::table& data,
                           const std::string& animal,
                           const std::string& key) {

    auto value = data["animales"][animal][key].value<int>();

    if (!value || *value <= 0) {
        throw std::runtime_error(
            "Valor invalido: animales." + animal + "." + key);
    }

    return *value;
}

static std::map<std::string, int> read_price_table(
    const toml::table& data,
    const std::string& section) {

    const auto* table = data[section].as_table();

    if (!table) {
        throw std::runtime_error("Seccion de precios inexistente: " + section);
    }

    std::map<std::string, int> prices;

    for (const auto& [key, node] : *table) {
        //value devuelve un optional con * se obtiene el int
        auto price = node.value<int>();

        if (!price || *price < 0) {
            throw std::runtime_error("Precio invalido: " + section + "." + std::string(key.str()));
        }

        prices.emplace(std::string(key.str()), *price);
    }

    return prices;
}

static int read_crop_int(const toml::table& data,
                  const std::string& crop,
                  const std::string& key,
                  bool allow_zero = false) {

    auto value = data["cultivos"][crop][key].value<int>();

    if (!value || *value < 0 || (!allow_zero && *value == 0)) {
        throw std::runtime_error(
            "Valor invalido: cultivos." + crop + "." + key);
    }

    return *value;
}

GameConfig GameConfig::load(const std::string& path) {
    const toml::table data = toml::parse_file(path);

    GameConfig config{};

    config.initial_health =
        read_positive_int(data, "jugador", "vida_inicial");

    config.initial_energy =
        read_positive_int(data, "jugador", "energia_inicial");

    config.sword_damage =
        read_positive_int(data, "jugador", "dano_espada");
    
    config.max_players =
        read_positive_int(data, "jugador", "max_jugadores");

    config.day_duration_seconds =
        read_positive_int(data, "tiempo", "duracion_dia_segundos");

    config.mining.energy_per_hit =
        read_mining_positive_int(data, "", "energia_por_golpe");
    config.mining.hits_required = {
        {ItemType::COAL, read_mining_positive_int(
            data, "golpes", "carbon")},
        {ItemType::LAPIS_LAZULI, read_mining_positive_int(
            data, "golpes", "lapislazuli")},
        {ItemType::SILVER, read_mining_positive_int(
            data, "golpes", "plata")},
        {ItemType::GOLD, read_mining_positive_int(
            data, "golpes", "oro")}
    };
    config.mining.lapis_break_percent = read_mining_percentage(
        data, "probabilidades", "rotura_lapislazuli_pct");
    config.mining.silver_herd_percent = read_mining_percentage(
        data, "probabilidades", "manada_plata_pct");

    config.buy_prices = read_price_table(data, "precios_compra");
    config.sell_prices = read_price_table(data, "precios_venta");

    config.crop_waterings = {
        {ItemType::STRAWBERRY,
         read_crop_int(data, "frutilla", "riegos_por_dia")},

        {ItemType::ONION,
         read_crop_int(data, "cebolla", "riegos_por_dia")},

        {ItemType::POTATO,
         read_crop_int(data, "papa", "riegos_por_dia")},

        {ItemType::PUMPKIN,
         read_crop_int(data, "calabaza", "riegos_por_dia")}
    };

    config.crop_growth_days = {
        {ItemType::STRAWBERRY,
         read_crop_int(data, "frutilla", "dias_crecimiento")},

        {ItemType::ONION,
         read_crop_int(data, "cebolla", "dias_crecimiento")},

        {ItemType::POTATO,
         read_crop_int(data, "papa", "dias_crecimiento")},

        {ItemType::PUMPKIN,
         read_crop_int(data, "calabaza", "dias_crecimiento")}
    };

    config.crop_regrowth_days = {
        {ItemType::STRAWBERRY,
         read_crop_int(data, "frutilla", "dias_rebrote", true)},

        {ItemType::ONION,
         read_crop_int(data, "cebolla", "dias_rebrote", true)},

        {ItemType::POTATO,
         read_crop_int(data, "papa", "dias_rebrote", true)},

        {ItemType::PUMPKIN,
         read_crop_int(data, "calabaza", "dias_rebrote", true)}
    };

    config.crop_missed_water_tolerance = {
        {ItemType::STRAWBERRY,
         read_crop_int(data, "frutilla",
                       "riegos_omitidos_permitidos", true)},

        {ItemType::ONION,
         read_crop_int(data, "cebolla",
                       "riegos_omitidos_permitidos", true)},

        {ItemType::POTATO,
         read_crop_int(data, "papa",
                       "riegos_omitidos_permitidos", true)},

        {ItemType::PUMPKIN,
         read_crop_int(data, "calabaza",
                       "riegos_omitidos_permitidos", true)}
    };

    config.cow_production_days =
        read_animal_int(data, "vaca", "dias_produccion");

    config.chicken_production_days =
        read_animal_int(data, "gallina", "dias_produccion");

    config.max_cows =
        read_animal_int(data, "vaca", "max_por_granja");

    config.max_chickens =
        read_animal_int(data, "gallina", "max_por_granja");

    config.till_energy_cost =
        read_positive_int(data, "energia_acciones", "preparar_tierra");

    config.plant_energy_cost =
        read_positive_int(data, "energia_acciones", "plantar");

    config.water_energy_cost =
        read_positive_int(data, "energia_acciones", "regar");

    config.harvest_energy_cost =
        read_positive_int(data, "energia_acciones", "cosechar");
    
    config.milk_energy_cost =
        read_positive_int(data, "energia_acciones", "ordenar_vaca");

    config.collect_egg_energy_cost =
        read_positive_int(data, "energia_acciones", "recoger_huevo");
    
    config.merchant_energy_cost =
        read_positive_int(data, "energia_acciones", "hablar_comerciante");

    config.quality_watering_minutes_per_point =
        read_positive_int(data, "calidad_cultivos", "minutos_riego_por_punto");

    config.quality_missed_watering_penalty =
        read_positive_int(data, "calidad_cultivos", "penalizacion_riego_omitido");

    config.quality_harvest_minutes_per_point =
        read_positive_int(data, "calidad_cultivos", "minutos_cosecha_por_punto");

    config.quality_luck_min_pct =
        read_positive_int(data, "calidad_cultivos", "suerte_min_pct");

    config.quality_luck_max_pct =
        read_positive_int(data, "calidad_cultivos", "suerte_max_pct");

    config.quality_good_threshold =
        read_positive_int(data, "calidad_cultivos", "umbral_bueno");

    config.quality_excellent_threshold =
        read_positive_int(data, "calidad_cultivos", "umbral_excelente");

    config.quality_incredible_threshold =
        read_positive_int(data, "calidad_cultivos", "umbral_increible");

    config.quality_perfect_threshold =
        read_positive_int(data, "calidad_cultivos", "umbral_perfecta");

    config.spike_period =
        read_positive_int(data, "traps", "spike_period");
    config.spike_active_time =
        read_positive_int(data, "traps", "spike_active_time");
    config.spike_damage =
        read_positive_int(data, "traps", "spike_damage");
    config.flame_period =
        read_positive_int(data, "traps", "flame_period");
    config.flame_active_time =
        read_positive_int(data, "traps", "flame_active_time");
    config.flame_damage =
        read_positive_int(data, "traps", "flame_damage");
    config.flame_max_length =
        read_positive_int(data, "traps", "flame_max_length");

    if (config.spike_active_time >= config.spike_period ||
        config.flame_active_time >= config.flame_period) {
        throw std::runtime_error(
            "traps: active_time must be smaller than period");
    }

    return config;
}