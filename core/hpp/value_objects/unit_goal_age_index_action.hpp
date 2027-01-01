#ifndef UNIT_GOAL_AGE_INDEX_ACTION_HPP
#define UNIT_GOAL_AGE_INDEX_ACTION_HPP

#include <variant>
#include "value_objects/unit_goal_age_insert.hpp"
#include "value_objects/unit_goal_age_erase.hpp"

using unit_goal_age_index_action = std::variant<unit_goal_age_insert, unit_goal_age_erase>;

#endif
