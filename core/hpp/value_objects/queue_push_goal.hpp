#ifndef QUEUE_PUSH_GOAL_HPP
#define QUEUE_PUSH_GOAL_HPP

#include <compare>
#include "value_objects/lineage.hpp"

struct queue_push_goal {
    const goal_lineage* gl;
    auto operator<=>(const queue_push_goal&) const = default;
};

#endif
