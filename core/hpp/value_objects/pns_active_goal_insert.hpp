#ifndef PNS_ACTIVE_GOAL_INSERT_HPP
#define PNS_ACTIVE_GOAL_INSERT_HPP

#include <compare>
#include "value_objects/lineage.hpp"

struct pns_active_goal_insert {
    const goal_lineage* gl;
    auto operator<=>(const pns_active_goal_insert&) const = default;
};

#endif
