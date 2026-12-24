#ifndef PNS_SHARED_REPRESENTATIVES_ACTION_HPP
#define PNS_SHARED_REPRESENTATIVES_ACTION_HPP

#include <variant>
#include "value_objects/pns_goal_representative_erase.hpp"
#include "value_objects/pns_goal_representative_insert.hpp"

using pns_shared_representatives_action = std::variant<pns_goal_representative_insert, pns_goal_representative_erase>;

#endif
