//
// Created by lorenzopuchetta on 6/11/26.
//

#include "map_types.h"

#include <stdexcept>

std::string zone_kind_to_string(ZoneKind kind) {
    switch (kind) {
        case ZoneKind::Farm: return "farm";
        case ZoneKind::Town: return "town";
        case ZoneKind::Mine: return "mine";
        case ZoneKind::Interior: return "interior";
    }
    throw std::invalid_argument("ZoneKind desconocida");
}

ZoneKind zone_kind_from_string(const std::string& str) {
    if (str == "farm") return ZoneKind::Farm;
    if (str == "town") return ZoneKind::Town;
    if (str == "mine") return ZoneKind::Mine;
    if (str == "interior") return ZoneKind::Interior;
    throw std::runtime_error("Tipo de zona (kind) invalido: " + str);
}

bool covers(const EntityPlacement& e, int x, int y) {
    return x >= e.x && x < e.x + e.w && y >= e.y && y < e.y + e.h;
}
