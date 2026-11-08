//
// Created by lorenzopuchetta on 3/11/26.
//

#ifndef STARDEW_VALLEY_TILE_CATALOG_H
#define STARDEW_VALLEY_TILE_CATALOG_H
#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <toml++/toml.hpp>

#include "map_types.h"


struct TileDef {
    uint16_t id = 0;
    std::string name;
    std::string sheet;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    std::string layer = "ground";
    bool walkable = true;
    std::vector<std::string> zones;
    int r = 100, g = 100, b = 100;
 };

class TilesCatalog {
public:
    static TilesCatalog load(const std::string& toml_path) {
        TilesCatalog catalog;
        toml::table data = toml::parse_file(toml_path);

        const toml::array* arr = data["tiles"].as_array();
        if (!arr) {
            throw std::runtime_error("tiles.toml no contiene [[tiles]]");
        }
        for (const auto& elem : *arr) {
            const toml::table* tbl = elem.as_table();
            if (!tbl) continue;

            TileDef def;
            int64_t raw_id = (*tbl)["id"].value_or<int64_t>(0);
            if (raw_id <= 0 || raw_id > 65535) {
                throw std::runtime_error("ID de tile invalido en tiles.toml");
            }
            def.id = static_cast<uint16_t>(raw_id);
            def.name = (*tbl)["name"].value_or(std::string("Unnamed"));
            def.sheet = (*tbl)["sheet"].value_or(std::string(""));
            def.x = (*tbl)["x"].value_or(0);
            def.y = (*tbl)["y"].value_or(0);
            def.w = (*tbl)["w"].value_or(0);
            def.h = (*tbl)["h"].value_or(0);
            def.layer = (*tbl)["layer"].value_or(std::string("ground"));
            def.walkable = (*tbl)["walkable"].value_or(true);

            if (const toml::array* z_arr = (*tbl)["zones"].as_array()) {
                for (const auto& z : *z_arr) {
                    def.zones.push_back(z.value_or(std::string("")));
                }
            }
            if (const toml::array* c_arr = (*tbl)["color"].as_array(); c_arr && c_arr->size() >= 3) {
                def.r = (*c_arr)[0].value_or(100);
                def.g = (*c_arr)[1].value_or(100);
                def.b = (*c_arr)[2].value_or(100);
            }

            catalog.by_id_[def.id] = def;
            catalog.list_.push_back(std::move(def));
        }

        return catalog;
    }

    const std::vector<TileDef>& all() const { return list_; }
    bool is_walkable(uint16_t id) const {
        if (id == EMPTY_TILE) return true;
        auto it = by_id_.find(id);
        return (it != by_id_.end()) ? it->second.walkable : false;
    }

private:
    std::vector<TileDef> list_;
    std::unordered_map<uint16_t, TileDef> by_id_;
};
#endif //STARDEW_VALLEY_TILE_CATALOG_H
