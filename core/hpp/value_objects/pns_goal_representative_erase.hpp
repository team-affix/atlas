#ifndef PNS_GOAL_REPRESENTATIVE_ERASE_HPP
#define PNS_GOAL_REPRESENTATIVE_ERASE_HPP

#include <compare>
#include <cstdint>
#include "value_objects/lineage.hpp"

struct pns_goal_representative_erase {
    const goal_lineage* gl;
    uint32_t representative;
    auto operator<=>(const pns_goal_representative_erase&) const = default;
};

#endif
