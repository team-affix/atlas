#ifndef PATTERN_MATCHER_HPP
#define PATTERN_MATCHER_HPP

#include <cstddef>
#include <optional>
#include <variant>
#include <vector>
#include "value_objects/framed_expr.hpp"

// Matches a term one way against a pattern: only the pattern's variables are filled in, never the term's. matched holds
// what each pattern variable stands for so far, and a variable seen again must stand for the same term. On failure,
// matched is left partly filled in.
template<typename IWhnf, typename IIdentical>
struct pattern_matcher {
    pattern_matcher(IWhnf& whnf, const IIdentical& identical);
    bool try_match(const expr* pattern, framed_expr term, std::vector<std::optional<framed_expr>>& matched) const;

private:
    IWhnf& whnf_;
    const IIdentical& identical_;
};

#define PATTERN_MATCHER_TEMPLATE template<typename IWhnf, typename IIdentical>
#define PATTERN_MATCHER          pattern_matcher<IWhnf, IIdentical>

PATTERN_MATCHER_TEMPLATE
PATTERN_MATCHER::pattern_matcher(IWhnf& whnf, const IIdentical& identical)
    : whnf_(whnf)
    , identical_(identical) {}

PATTERN_MATCHER_TEMPLATE
bool PATTERN_MATCHER::try_match(const expr* pattern, framed_expr term,
                                std::vector<std::optional<framed_expr>>& matched) const {
    if (const expr::var* variable = std::get_if<expr::var>(&pattern->content)) {
        std::optional<framed_expr>& stands_for = matched.at(variable->index);
        if (stands_for.has_value())
            return identical_.identical(stands_for.value(), term);
        stands_for = term;
        return true;
    }
    const expr::functor& pattern_functor = std::get<expr::functor>(pattern->content);
    const framed_expr bound = whnf_.whnf(term);
    const expr::functor* functor = std::get_if<expr::functor>(&bound.skeleton->content);
    if (functor == nullptr)
        return false;
    if (functor->id != pattern_functor.id || functor->args.size() != pattern_functor.args.size())
        return false;
    for (size_t i = 0; i < functor->args.size(); ++i) {
        if (!try_match(pattern_functor.args[i], {functor->args[i], bound.frame_offset}, matched))
            return false;
    }
    return true;
}

#undef PATTERN_MATCHER
#undef PATTERN_MATCHER_TEMPLATE

#endif
