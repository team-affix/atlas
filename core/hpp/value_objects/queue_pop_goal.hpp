#ifndef QUEUE_POP_GOAL_HPP
#define QUEUE_POP_GOAL_HPP

#include <compare>
#include "value_objects/lineage.hpp"

struct queue_pop_goal {
    const goal_lineage* gl;
    auto operator<=>(const queue_pop_goal&) const = default;
};

#endif
