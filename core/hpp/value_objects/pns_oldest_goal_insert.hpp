#ifndef PNS_OLDEST_GOAL_INSERT_HPP
#define PNS_OLDEST_GOAL_INSERT_HPP

#include <compare>
#include <cstddef>
#include "value_objects/lineage.hpp"

struct pns_oldest_goal_insert {
    const goal_lineage* gl;
    size_t rank;
    auto operator<=>(const pns_oldest_goal_insert&) const = default;
};

#endif
