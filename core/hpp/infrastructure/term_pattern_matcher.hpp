#ifndef TERM_PATTERN_MATCHER_HPP
#define TERM_PATTERN_MATCHER_HPP

#include <cstddef>
#include <variant>
#include "value_objects/framed_expr.hpp"
#include "value_objects/term_pattern.hpp"

// Matches a term one way against a pattern, for guides: true if the term already has the pattern's shape. It binds
// nothing, an unbound variable matches only a pattern for any term, and it looks no deeper than the pattern does.
template<typename ISolverView>
struct term_pattern_matcher {
    bool matches(const ISolverView& view, framed_expr term, const term_pattern& pattern) const;
};

#define TERM_PATTERN_MATCHER_TEMPLATE template<typename ISolverView>
#define TERM_PATTERN_MATCHER          term_pattern_matcher<ISolverView>

TERM_PATTERN_MATCHER_TEMPLATE
bool TERM_PATTERN_MATCHER::matches(const ISolverView& view, framed_expr term, const term_pattern& pattern) const {
    if (!pattern.functor_name.has_value())
        return true;
    const framed_expr bound = view.whnf(view.maker, term);
    if (!std::holds_alternative<expr::functor>(bound.skeleton->content))
        return false;
    const expr::functor& functor = std::get<expr::functor>(bound.skeleton->content);
    if (functor.args.size() != pattern.args.size())
        return false;
    if (view.get_functor_name(view.maker, functor.id) != pattern.functor_name.value())
        return false;
    for (size_t i = 0; i < functor.args.size(); ++i) {
        if (!matches(view, framed_expr{functor.args[i], bound.frame_offset}, pattern.args[i]))
            return false;
    }
    return true;
}

#undef TERM_PATTERN_MATCHER
#undef TERM_PATTERN_MATCHER_TEMPLATE

#endif
