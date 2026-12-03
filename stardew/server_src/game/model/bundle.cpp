#include "bundle.h"

std::string Bundle::note() const { return ""; }

BundleDTO Bundle::to_dto() const {
    return BundleDTO{.name = name(),
                     .reward = reward_text(),
                     .note = note(),
                     .completed = is_complete(),
                     .entries = entries()};
}
