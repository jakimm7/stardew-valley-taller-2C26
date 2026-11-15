//
// Created by lorenzopuchetta on 8/11/26.
//

#include "toml_read.h"

namespace {

std::string field(std::string_view key) {
    return "campo '" + std::string(key) + "'";
}

int checked_int(const toml::node_view<const toml::node>& node, std::string_view key, int min_val, int max_val) {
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

namespace TomlRead {

int read_int(const toml::table& tbl, std::string_view key, int def, int min_val, int max_val) {
    const auto node = tbl[key];
    if (!node) {
        return def;
    }
    return checked_int(node, key, min_val, max_val);
}

int read_required_int(const toml::table& tbl, std::string_view key, int min_val, int max_val) {
    const auto node = tbl[key];
    if (!node) {
        throw std::runtime_error("falta el " + field(key));
    }
    return checked_int(node, key, min_val, max_val);
}

bool read_bool(const toml::table& tbl, std::string_view key, bool def) {
    const auto node = tbl[key];
    if (!node) {
        return def;
    }
    if (!node.is_boolean()) {
        throw std::runtime_error(field(key) + " debe ser true o false");
    }
    return *node.value<bool>();
}

std::string read_string(const toml::table& tbl, std::string_view key, std::string_view def) {
    const auto node = tbl[key];
    if (!node) {
        return std::string(def);
    }
    if (!node.is_string()) {
        throw std::runtime_error(field(key) + " debe ser un texto");
    }
    return *node.value<std::string>();
}

std::string read_required_string(const toml::table& tbl, std::string_view key) {
    std::string val = read_string(tbl, key, "");
    if (val.empty()) {
        throw std::runtime_error("falta el " + field(key) + " o esta vacio");
    }
    return val;
}

}  // namespace TomlRead
