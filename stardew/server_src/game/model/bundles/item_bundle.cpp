#include "item_bundle.h"

#include <algorithm>

ItemBundle::ItemBundle(std::vector<ItemRequirement> req): requirements(req) {}

uint8_t ItemBundle::accept_item(const Item& item) {
    for (ItemRequirement& req: requirements) {
        if (item.type == req.type && item.quality >= req.min_quality &&
            !is_quantity_finished(req)) {
            uint8_t accepted = std::min<uint8_t>(item.quantity, req.required - req.donated);
            req.donated += accepted;
            return accepted;
        }
    }
    return NOTHING_ACCEPTED;
}

bool ItemBundle::is_quantity_finished(const ItemRequirement& req) const {
    return req.donated >= req.required;
}

void ItemBundle::force_complete() {
    for (ItemRequirement& req: requirements) req.donated = req.required;
}

bool ItemBundle::is_complete() const {
    for (const ItemRequirement& req: requirements) {
        if (!is_quantity_finished(req)) {
            return false;
        }
    }
    return true;
}

std::vector<uint32_t> ItemBundle::progress() const {
    std::vector<uint32_t> donated;
    for (const ItemRequirement& req: requirements) {
        donated.push_back(req.donated);
    }
    return donated;
}

void ItemBundle::restore(const std::vector<uint32_t>& progress) {
    size_t count = std::min(progress.size(), requirements.size());
    for (size_t i = 0; i < count; i++) {
        requirements[i].donated = static_cast<uint8_t>(progress[i]);
    }
}

std::vector<BundleEntryDTO> ItemBundle::entries() const {
    std::vector<BundleEntryDTO> entries;
    for (const ItemRequirement& req: requirements) {
        entries.push_back(BundleEntryDTO{.item_id = req.type,
                                         .min_quality = req.min_quality,
                                         .label = item_name(req.type),
                                         .donated = req.donated,
                                         .required = req.required});
    }
    return entries;
}
