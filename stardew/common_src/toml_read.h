#ifndef STARDEW_VALLEY_TOML_READ_H
#define STARDEW_VALLEY_TOML_READ_H

#include <functional>
#include <string>
#include <string_view>

#include <toml++/toml.hpp>

class TomlRead {
public:
    static int read_int(const toml::table& tbl, std::string_view key, int def, int min_val,
                        int max_val);
    static int read_required_int(const toml::table& tbl, std::string_view key, int min_val,
                                 int max_val);

    static bool read_bool(const toml::table& tbl, std::string_view key, bool def);

    static std::string read_string(const toml::table& tbl, std::string_view key,
                                   std::string_view def);
    static std::string read_required_string(const toml::table& tbl,
                                            std::string_view key);  // no vacio

    static void for_each_table(const toml::table& tbl, std::string_view key,
                               std::string_view item_name,
                               const std::function<void(const toml::table&)>& fn);
};

#endif  // STARDEW_VALLEY_TOML_READ_H
