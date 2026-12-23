#ifndef PNS_OLDEST_GOALS_ACTION_HPP
#define PNS_OLDEST_GOALS_ACTION_HPP

#include <variant>
#include "value_objects/pns_oldest_goal_erase.hpp"
#include "value_objects/pns_oldest_goal_insert.hpp"

using pns_oldest_goals_action = std::variant<pns_oldest_goal_insert, pns_oldest_goal_erase>;

#endif
