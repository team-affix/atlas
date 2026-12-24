#ifndef PNS_ACTIVE_GOALS_ACTION_HPP
#define PNS_ACTIVE_GOALS_ACTION_HPP

#include <variant>
#include "value_objects/pns_active_goal_erase.hpp"
#include "value_objects/pns_active_goal_insert.hpp"

using pns_active_goals_action = std::variant<pns_active_goal_insert, pns_active_goal_erase>;

#endif
