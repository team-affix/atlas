#ifndef PNS_GOAL_CHOICE_HPP
#define PNS_GOAL_CHOICE_HPP

#include <compare>
#include "value_objects/lineage.hpp"

// The goal to resolve next at a path, and whether it is resolved as a unit goal (through its one candidate) rather
// than by taking its turn.
struct pns_goal_choice {
    const goal_lineage* goal;
    bool unit;
    auto operator<=>(const pns_goal_choice&) const = default;
};

#endif
