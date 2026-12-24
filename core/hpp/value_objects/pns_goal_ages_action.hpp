#ifndef PNS_GOAL_AGES_ACTION_HPP
#define PNS_GOAL_AGES_ACTION_HPP

#include <variant>
#include "value_objects/pns_goal_age_erase.hpp"
#include "value_objects/pns_goal_age_insert.hpp"

using pns_goal_ages_action = std::variant<pns_goal_age_insert, pns_goal_age_erase>;

#endif
