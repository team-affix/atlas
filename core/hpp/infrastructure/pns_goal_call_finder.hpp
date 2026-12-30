#ifndef PNS_GOAL_CALL_FINDER_HPP
#define PNS_GOAL_CALL_FINDER_HPP

#include <cstdint>
#include <unordered_map>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"

// Finds the call a goal makes: its expression under the current bindings, with its variables renumbered in the order
// they first occur. Goals equal up to renaming make the same call, and calls are interned, so they are one pointer.
template<typename IGetGoalExpr, typename INormalize>
struct pns_goal_call_finder {
    pns_goal_call_finder(const IGetGoalExpr& get_goal_expr, INormalize& normalize);
    const expr* find_call(const goal_lineage* gl);

private:
    const IGetGoalExpr& get_goal_expr_;
    INormalize& normalize_;
};

#define PNS_GOAL_CALL_FINDER_TEMPLATE template<typename IGetGoalExpr, typename INormalize>
#define PNS_GOAL_CALL_FINDER pns_goal_call_finder<IGetGoalExpr, INormalize>

PNS_GOAL_CALL_FINDER_TEMPLATE
PNS_GOAL_CALL_FINDER::pns_goal_call_finder(const IGetGoalExpr& get_goal_expr, INormalize& normalize)
    : get_goal_expr_(get_goal_expr)
    , normalize_(normalize) {}

PNS_GOAL_CALL_FINDER_TEMPLATE
const expr* PNS_GOAL_CALL_FINDER::find_call(const goal_lineage* gl) {
    std::unordered_map<uint32_t, uint32_t> translation;
    return normalize_.normalize(get_goal_expr_.get(gl), 0, translation);
}

#undef PNS_GOAL_CALL_FINDER
#undef PNS_GOAL_CALL_FINDER_TEMPLATE

#endif
