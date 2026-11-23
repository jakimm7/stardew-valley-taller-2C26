#include "item_set.h"

#include <algorithm>

ItemSet::ItemSet(std::vector<ItemRequirement> req): requirements(req) {}

uint8_t ItemSet::accept_item(const Item& item) {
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

bool ItemSet::is_quantity_finished(const ItemRequirement& req) const {
    return req.donated >= req.required;
}

void ItemSet::force_complete() {
    for (ItemRequirement& req: requirements) req.donated = req.required;
}

bool ItemSet::is_complete() const {
    for (const ItemRequirement& req: requirements) {
        if (!is_quantity_finished(req)) {
            return false;
        }
    }
    return true;
}

std::vector<uint32_t> ItemSet::progress() const {
    std::vector<uint32_t> donated;
    for (const ItemRequirement& req: requirements) {
        donated.push_back(req.donated);
    }
    return donated;
}

void ItemSet::restore(const std::vector<uint32_t>& progress) {
    size_t count = std::min(progress.size(), requirements.size());
    for (size_t i = 0; i < count; i++) {
        requirements[i].donated = static_cast<uint8_t>(progress[i]);
    }
}

std::string ItemSet::progress_text() const {
    std::string text;
    for (const ItemRequirement& req: requirements) {
        if (!text.empty()) {
            text += ", ";
        }
        text += item_name(req.type) + " " + std::to_string(req.donated) + "/" +
                std::to_string(req.required);
    }
    return text;
}
