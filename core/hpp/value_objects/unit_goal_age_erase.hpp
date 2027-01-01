#ifndef UNIT_GOAL_AGE_ERASE_HPP
#define UNIT_GOAL_AGE_ERASE_HPP

#include <compare>
#include <cstdint>
#include "value_objects/lineage.hpp"

struct unit_goal_age_erase {
    const goal_lineage* gl;
    uint64_t age;
    auto operator<=>(const unit_goal_age_erase&) const = default;
};

#endif
