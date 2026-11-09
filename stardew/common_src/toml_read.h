//
// Created by lorenzopuchetta on 8/11/26.
//

#ifndef STARDEW_VALLEY_TOML_READ_H
#define STARDEW_VALLEY_TOML_READ_H

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <toml++/toml.hpp>

// Helpers de lectura TOML compartidos por world_map_io y tile_catalog.
namespace TomlRead {

int read_int(const toml::table& tbl, std::string_view key, int def, int min_val, int max_val);

int read_required_int(const toml::table& tbl, std::string_view key, int min_val, int max_val);

bool read_bool(const toml::table& tbl, std::string_view key, bool def);

std::string read_string(const toml::table& tbl, std::string_view key, std::string_view def);

std::string read_required_string(const toml::table& tbl, std::string_view key);

template <typename T>
std::vector<T> read_cells(const toml::table& tbl, std::string_view key, size_t total, int64_t max_val) {
    const std::string field = "campo '" + std::string(key) + "'";
    const toml::array* arr = tbl[key].as_array();
    if (!arr) {
        throw std::runtime_error("falta el " + field + " (arreglo de cols * rows)");
    }
    if (arr->size() != total) {
        throw std::runtime_error(field + " tiene " + std::to_string(arr->size()) +
                                 " celdas y se esperaban cols * rows = " + std::to_string(total));
    }
    std::vector<T> result;
    result.reserve(total);
    for (size_t i = 0; i < arr->size(); i++) {
        const toml::node& elem = (*arr)[i];
        const auto val = elem.value<int64_t>();
        if (!elem.is_integer() || !val || *val < 0 || *val > max_val) {
            throw std::runtime_error(field + ": valor invalido en la celda " + std::to_string(i));
        }
        result.push_back(static_cast<T>(*val));
    }
    return result;
}

template <typename T>
toml::array write_cells(const std::vector<T>& cells) {
    toml::array arr;
    arr.reserve(cells.size());
    for (T val : cells) {
        arr.push_back(static_cast<int64_t>(val));
    }
    return arr;
}

// Recorre un arreglo de tablas ([[key]]) y llama a `fn` con cada una.
template <typename Fn>
void for_each_table(const toml::table& tbl, std::string_view key, std::string_view item_name, Fn fn) {
    const toml::array* arr = tbl[key].as_array();
    if (!arr) {
        return;
    }
    for (size_t i = 0; i < arr->size(); i++) {
        const std::string ctx = std::string(item_name) + " #" + std::to_string(i);
        const toml::table* item = (*arr)[i].as_table();
        if (!item) {
            throw std::runtime_error(ctx + ": no es una tabla");
        }
        try {
            fn(*item);
        } catch (const std::exception& e) {
            throw std::runtime_error(ctx + ": " + e.what());
        }
    }
}

}  // namespace TomlRead

#endif  // STARDEW_VALLEY_TOML_READ_H
