#ifndef IDENTICAL_TERM_CHECKER_HPP
#define IDENTICAL_TERM_CHECKER_HPP

#include <cstddef>
#include <variant>
#include "value_objects/framed_expr.hpp"

// Tells whether two terms are the same term under the current bindings. It binds nothing, so two different unbound
// variables are not the same.
template<typename IWhnf, typename IGlobalize>
struct identical_term_checker {
    identical_term_checker(IWhnf& whnf, const IGlobalize& globalize);
    bool identical(framed_expr left, framed_expr right) const;

private:
    IWhnf& whnf_;
    const IGlobalize& globalize_;
};

#define IDENTICAL_TERM_CHECKER_TEMPLATE template<typename IWhnf, typename IGlobalize>
#define IDENTICAL_TERM_CHECKER          identical_term_checker<IWhnf, IGlobalize>

IDENTICAL_TERM_CHECKER_TEMPLATE
IDENTICAL_TERM_CHECKER::identical_term_checker(IWhnf& whnf, const IGlobalize& globalize)
    : whnf_(whnf)
    , globalize_(globalize) {}

IDENTICAL_TERM_CHECKER_TEMPLATE
bool IDENTICAL_TERM_CHECKER::identical(framed_expr left, framed_expr right) const {
    if (left == right)
        return true;
    const framed_expr bound_left = whnf_.whnf(left);
    const framed_expr bound_right = whnf_.whnf(right);
    const expr::var* left_var = std::get_if<expr::var>(&bound_left.skeleton->content);
    const expr::var* right_var = std::get_if<expr::var>(&bound_right.skeleton->content);
    if (left_var != nullptr && right_var != nullptr)
        return globalize_.globalize(bound_left.frame_offset, left_var->index)
            == globalize_.globalize(bound_right.frame_offset, right_var->index);
    if (left_var != nullptr || right_var != nullptr)
        return false;
    const expr::functor& left_functor = std::get<expr::functor>(bound_left.skeleton->content);
    const expr::functor& right_functor = std::get<expr::functor>(bound_right.skeleton->content);
    if (left_functor.id != right_functor.id || left_functor.args.size() != right_functor.args.size())
        return false;
    for (size_t i = 0; i < left_functor.args.size(); ++i) {
        if (!identical({left_functor.args[i], bound_left.frame_offset},
                       {right_functor.args[i], bound_right.frame_offset}))
            return false;
    }
    return true;
}

#undef IDENTICAL_TERM_CHECKER
#undef IDENTICAL_TERM_CHECKER_TEMPLATE

#endif
