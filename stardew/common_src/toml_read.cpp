//
// Created by lorenzopuchetta on 8/11/26.
//

#include "toml_read.h"

#include <cstdint>
#include <stdexcept>

namespace {

std::string field(std::string_view key) { return "campo '" + std::string(key) + "'"; }

int checked_int(const toml::node_view<const toml::node>& node, std::string_view key, int min_val,
                int max_val) {
    if (!node.is_integer()) {
        throw std::runtime_error(field(key) + " debe ser un entero");
    }
    const int64_t val = *node.value<int64_t>();
    if (val < min_val || val > max_val) {
        throw std::runtime_error(field(key) + " fuera de rango [" + std::to_string(min_val) + ", " +
                                 std::to_string(max_val) + "]: " + std::to_string(val));
    }
    return static_cast<int>(val);
}

}  // namespace

int TomlRead::read_int(const toml::table& tbl, std::string_view key, int def, int min_val,
                       int max_val) {
    const auto node = tbl[key];
    if (!node) {
        return def;
    }
    return checked_int(node, key, min_val, max_val);
}

int TomlRead::read_required_int(const toml::table& tbl, std::string_view key, int min_val,
                                int max_val) {
    const auto node = tbl[key];
    if (!node) {
        throw std::runtime_error("falta el " + field(key));
    }
    return checked_int(node, key, min_val, max_val);
}

bool TomlRead::read_bool(const toml::table& tbl, std::string_view key, bool def) {
    const auto node = tbl[key];
    if (!node) {
        return def;
    }
    if (!node.is_boolean()) {
        throw std::runtime_error(field(key) + " debe ser true o false");
    }
    return *node.value<bool>();
}

std::string TomlRead::read_string(const toml::table& tbl, std::string_view key,
                                  std::string_view def) {
    const auto node = tbl[key];
    if (!node) {
        return std::string(def);
    }
    if (!node.is_string()) {
        throw std::runtime_error(field(key) + " debe ser un texto");
    }
    return *node.value<std::string>();
}

std::string TomlRead::read_required_string(const toml::table& tbl, std::string_view key) {
    std::string val = read_string(tbl, key, "");
    if (val.empty()) {
        throw std::runtime_error("falta el " + field(key) + " o esta vacio");
    }
    return val;
}


void TomlRead::for_each_table(const toml::table& tbl, std::string_view key,
                              std::string_view item_name,
                              const std::function<void(const toml::table&)>& fn) {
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
