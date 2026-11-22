#ifndef __ITEM_SET_H__
#define __ITEM_SET_H__

#include <cstdint>
#include <string>
#include <vector>

#include "../set.h"

struct ItemRequirement {
    uint16_t type;
    uint8_t min_quality;
    uint8_t required;
    uint8_t donated = 0;
};

class ItemSet: public Set {
private:
    std::vector<ItemRequirement> requirements;

    bool is_quantity_finished(const ItemRequirement& req) const;

public:
    explicit ItemSet(std::vector<ItemRequirement> requirements);

    uint8_t accept_item(const Item& item) override;
    void force_complete() override;
    bool is_complete() const override;
    std::string progress_text() const override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
