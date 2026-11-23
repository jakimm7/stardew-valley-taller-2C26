//
// Created by lorenzopuchetta on 8/11/26.
//

#ifndef STARDEW_VALLEY_TOML_READ_H
#define STARDEW_VALLEY_TOML_READ_H

#include <functional>
#include <string>
#include <string_view>

#include <toml++/toml.hpp>

// Lectura de campos TOML con rango y mensajes de error claros ("campo 'x' fuera de rango [0, 10]:
// 12").
class TomlRead {
public:
    // Si el campo falta devuelve `def`; si esta, tiene que ser entero dentro de [min_val, max_val].
    static int read_int(const toml::table& tbl, std::string_view key, int def, int min_val,
                        int max_val);
    static int read_required_int(const toml::table& tbl, std::string_view key, int min_val,
                                 int max_val);

    static bool read_bool(const toml::table& tbl, std::string_view key, bool def);

    static std::string read_string(const toml::table& tbl, std::string_view key,
                                   std::string_view def);
    static std::string read_required_string(const toml::table& tbl,
                                            std::string_view key);  // no vacio

    // Recorre un arreglo de tablas ([[key]]) y llama a `fn` con cada una. Si `fn` tira, el error
    static void for_each_table(const toml::table& tbl, std::string_view key,
                               std::string_view item_name,
                               const std::function<void(const toml::table&)>& fn);
};

#endif  // STARDEW_VALLEY_TOML_READ_H
