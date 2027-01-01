#ifndef UNIT_GOAL_QUEUE_ACTION_HPP
#define UNIT_GOAL_QUEUE_ACTION_HPP

#include <variant>
#include "value_objects/queue_push_goal.hpp"
#include "value_objects/queue_pop_goal.hpp"

using unit_goal_queue_action = std::variant<queue_push_goal, queue_pop_goal>;

#endif
