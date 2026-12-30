#ifndef SOLVER_VIEW_HPP
#define SOLVER_VIEW_HPP

#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include "framed_expr.hpp"
#include "lineage.hpp"
#include "rule.hpp"

// What a guide can ask about the problem being solved. Every function takes maker as its first argument, e.g.
// view.whnf(view.maker, term), and answers for the moment it is called: ask again rather than keep an answer.
// Guides are compiled separately, so any change here must raise k_guide_version.
struct solver_view {
    const void* maker;
    const std::set<const goal_lineage*>& (*list_active_goals)(const void* maker);
    framed_expr (*get_goal_expr)(const void* maker, const goal_lineage* gl);
    // What the term is bound to: a functor, or a variable that is still unbound. Its arguments are not followed.
    framed_expr (*whnf)(const void* maker, framed_expr term);
    std::vector<rule_id> (*list_candidates)(const void* maker, const goal_lineage* gl);
    const rule* (*get_rule)(const void* maker, rule_id id);
    const std::string& (*get_functor_name)(const void* maker, uint32_t functor_id);
    bool operator==(const solver_view&) const = default;
};

#endif
