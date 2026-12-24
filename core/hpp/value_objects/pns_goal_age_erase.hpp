#ifndef PNS_GOAL_AGE_ERASE_HPP
#define PNS_GOAL_AGE_ERASE_HPP

#include <compare>
#include <cstddef>
#include "value_objects/lineage.hpp"

struct pns_goal_age_erase {
    const goal_lineage* gl;
    size_t rank;
    auto operator<=>(const pns_goal_age_erase&) const = default;
};

#endif
