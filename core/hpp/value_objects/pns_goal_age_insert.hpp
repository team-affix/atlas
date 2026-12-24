#ifndef PNS_GOAL_AGE_INSERT_HPP
#define PNS_GOAL_AGE_INSERT_HPP

#include <compare>
#include <cstddef>
#include "value_objects/lineage.hpp"

struct pns_goal_age_insert {
    const goal_lineage* gl;
    size_t rank;
    auto operator<=>(const pns_goal_age_insert&) const = default;
};

#endif
