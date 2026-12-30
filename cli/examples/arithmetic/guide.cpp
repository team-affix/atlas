// A guide for db.chc in this folder. Build it with `make guides`, then pass --guide build/guides/arithmetic.so.
//
// add and mul recurse on one of their numbers, so they end quickly once that number is known and can go on forever
// before it is. This guide works on the ones that are ready, and leaves the ones that are not until last.

#include <optional>
#include <vector>
#include "infrastructure/guide_definition_maker.hpp"
#include "infrastructure/term_pattern_matcher.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/solver_view.hpp"
#include "value_objects/term_pattern.hpp"

struct arithmetic_guide {
    arithmetic_guide();
    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view);
    std::optional<rule_id> try_choose_candidate(const solver_view& view, const goal_lineage* gl,
                                                const std::vector<rule_id>& candidates);

private:
    bool matches_any(const solver_view& view, framed_expr term, const std::vector<term_pattern>& patterns) const;

    term_pattern_matcher<solver_view> matcher_;
    std::vector<term_pattern> ready_;
    std::vector<term_pattern> growing_;
};

arithmetic_guide::arithmetic_guide()
    : matcher_()
    , ready_()
    , growing_() {
    const term_pattern any{.functor_name = std::nullopt, .args = {}};
    const term_pattern zero{.functor_name = "zero", .args = {}};
    const term_pattern suc{.functor_name = "suc", .args = {any}};
    ready_ = {
        term_pattern{.functor_name = "add", .args = {zero, any, any}},
        term_pattern{.functor_name = "add", .args = {suc, any, any}},
        term_pattern{.functor_name = "add", .args = {any, any, zero}},
        term_pattern{.functor_name = "add", .args = {any, any, suc}},
        term_pattern{.functor_name = "mul", .args = {zero, any, any}},
        term_pattern{.functor_name = "mul", .args = {suc, any, any}}};
    growing_ = {
        term_pattern{.functor_name = "add", .args = {any, any, any}},
        term_pattern{.functor_name = "mul", .args = {any, any, any}}};
}

std::optional<const goal_lineage*> arithmetic_guide::try_choose_goal(const solver_view& view) {
    std::optional<const goal_lineage*> other;
    for (const goal_lineage* gl : view.list_active_goals(view.maker)) {
        const framed_expr goal = view.get_goal_expr(view.maker, gl);
        if (matches_any(view, goal, ready_))
            return gl;
        if (!other.has_value() && !matches_any(view, goal, growing_))
            other = gl;
    }
    return other;
}

std::optional<rule_id> arithmetic_guide::try_choose_candidate(const solver_view&, const goal_lineage*,
                                                              const std::vector<rule_id>&) {
    return std::nullopt;
}

bool arithmetic_guide::matches_any(const solver_view& view, framed_expr term,
                                   const std::vector<term_pattern>& patterns) const {
    for (const term_pattern& pattern : patterns) {
        if (matcher_.matches(view, term, pattern))
            return true;
    }
    return false;
}

ATLAS_GUIDE(arithmetic_guide)
