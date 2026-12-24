#ifndef PNS_ACTIVE_GOAL_ERASE_HPP
#define PNS_ACTIVE_GOAL_ERASE_HPP

#include <compare>
#include "value_objects/lineage.hpp"

struct pns_active_goal_erase {
    const goal_lineage* gl;
    auto operator<=>(const pns_active_goal_erase&) const = default;
};

#endif
