#ifndef PNS_OLDEST_GOAL_ERASE_HPP
#define PNS_OLDEST_GOAL_ERASE_HPP

#include <compare>
#include <cstddef>
#include "value_objects/lineage.hpp"

struct pns_oldest_goal_erase {
    const goal_lineage* gl;
    size_t rank;
    auto operator<=>(const pns_oldest_goal_erase&) const = default;
};

#endif
