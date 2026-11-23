//
// Created by lorenzopuchetta on 6/11/26.
//

#include "map_types.h"

#include <stdexcept>

std::string ZoneKindNames::to_string(ZoneKind kind) {
    switch (kind) {
        case ZoneKind::Farm:
            return "farm";
        case ZoneKind::Town:
            return "town";
        case ZoneKind::Mine:
            return "mine";
        case ZoneKind::Interior:
            return "interior";
    }
    throw std::invalid_argument("ZoneKind desconocida");
}

ZoneKind ZoneKindNames::from_string(const std::string& str) {
    if (str == "farm")
        return ZoneKind::Farm;
    if (str == "town")
        return ZoneKind::Town;
    if (str == "mine")
        return ZoneKind::Mine;
    if (str == "interior")
        return ZoneKind::Interior;
    throw std::runtime_error("Tipo de zona (kind) invalido: " + str);
}
