#ifndef FUNCTION_EVALUATOR_HPP
#define FUNCTION_EVALUATOR_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>
#include "infrastructure/functor_names.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/function_case.hpp"
#include "debug_assert.hpp"

// Tells whether a condition of a guard or a step holds. ?X holds if X is an unbound variable, !C if C does not hold,
// T =.. L if T is a functor and L matches the list of its name and arguments, and P := C if the call C gives a result
// that P matches. The first line of the function whose head matches the call and whose guard holds decides the call:
// it gives that line's result if the line's steps all hold, and nothing otherwise. Each line tried gets a frame of
// its own. A call no line decides gives nothing.
template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, typename IBindPatternVariables,
         typename IWhnf, typename IMakeFunctor>
struct function_evaluator {
    function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables, IWhnf& whnf,
                       IMakeFunctor& make_functor);
    bool holds(const expr* condition, uint32_t frame_offset);
    bool holds_all(const std::vector<const expr*>& conditions, uint32_t frame_offset);

private:
    using matched_t = std::vector<std::optional<framed_expr>>;

    std::optional<framed_expr> call(const expr* called, uint32_t frame_offset);
    bool decompose(const expr* decomposed, const expr* list, uint32_t frame_offset);
    bool try_match_pattern(const expr* pattern, framed_expr value, uint32_t frame_offset);
    void collect_bound_variables(const expr* pattern, uint32_t frame_offset, matched_t& bound);

    const IListFunctionCases& list_function_cases_;
    const ITryMatch& try_match_;
    IBumpFrame& bump_frame_;
    IBindPatternVariables& bind_pattern_variables_;
    IWhnf& whnf_;
    IMakeFunctor& make_functor_;
};

#define FUNCTION_EVALUATOR_TEMPLATE \
    template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, \
             typename IBindPatternVariables, typename IWhnf, typename IMakeFunctor>
#define FUNCTION_EVALUATOR \
    function_evaluator<IListFunctionCases, ITryMatch, IBumpFrame, IBindPatternVariables, IWhnf, IMakeFunctor>

FUNCTION_EVALUATOR_TEMPLATE
FUNCTION_EVALUATOR::function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables,
                                       IWhnf& whnf, IMakeFunctor& make_functor)
    : list_function_cases_(list_function_cases)
    , try_match_(try_match)
    , bump_frame_(bump_frame)
    , bind_pattern_variables_(bind_pattern_variables)
    , whnf_(whnf)
    , make_functor_(make_functor) {}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::holds(const expr* condition, uint32_t frame_offset) {
    const expr::functor& functor = std::get<expr::functor>(condition->content);
    if (functor.id == k_is_variable_functor_id) {
        const framed_expr bound = whnf_.whnf({functor.args[0], frame_offset});
        return std::holds_alternative<expr::var>(bound.skeleton->content);
    }
    if (functor.id == k_not_functor_id)
        return !holds(functor.args[0], frame_offset);
    if (functor.id == k_decompose_functor_id)
        return decompose(functor.args[0], functor.args[1], frame_offset);
    DEBUG_ASSERT(functor.id == k_call_functor_id);
    const std::optional<framed_expr> result = call(functor.args[1], frame_offset);
    if (!result.has_value())
        return false;
    return try_match_pattern(functor.args[0], result.value(), frame_offset);
}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::holds_all(const std::vector<const expr*>& conditions, uint32_t frame_offset) {
    for (const expr* condition : conditions) {
        if (!holds(condition, frame_offset))
            return false;
    }
    return true;
}

FUNCTION_EVALUATOR_TEMPLATE
std::optional<framed_expr> FUNCTION_EVALUATOR::call(const expr* called, uint32_t frame_offset) {
    const expr::functor& functor = std::get<expr::functor>(called->content);
    for (const function_case& tried : list_function_cases_.list_cases(functor.id, functor.args.size())) {
        matched_t matched(tried.var_count);
        if (!try_match_.try_match(tried.head, {called, frame_offset}, matched))
            continue;
        const uint32_t case_frame_offset = bump_frame_.bump(tried.var_count);
        bind_pattern_variables_.bind_pattern_variables(case_frame_offset, matched);
        if (!holds_all(tried.guard, case_frame_offset))
            continue;
        if (!holds_all(tried.steps, case_frame_offset))
            return std::nullopt;
        return framed_expr{tried.result, case_frame_offset};
    }
    return std::nullopt;
}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::decompose(const expr* decomposed, const expr* list, uint32_t frame_offset) {
    const framed_expr bound = whnf_.whnf({decomposed, frame_offset});
    const expr::functor* functor = std::get_if<expr::functor>(&bound.skeleton->content);
    if (functor == nullptr)
        return false;
    const expr* name_and_args = make_functor_.make_functor(k_nil_functor_id, {});
    for (size_t i = functor->args.size(); i > 0; --i)
        name_and_args = make_functor_.make_functor(k_cons_functor_id, {functor->args[i - 1], name_and_args});
    const expr* name = make_functor_.make_functor(functor->id, {});
    name_and_args = make_functor_.make_functor(k_cons_functor_id, {name, name_and_args});
    return try_match_pattern(list, {name_and_args, bound.frame_offset}, frame_offset);
}

// The pattern is in the frame of its line, where some of its variables may have a value already. Those stand for
// themselves in the match, so they are compared, and only the others are bound, and only if the whole pattern
// matched.
FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::try_match_pattern(const expr* pattern, framed_expr value, uint32_t frame_offset) {
    matched_t bound_before;
    collect_bound_variables(pattern, frame_offset, bound_before);
    matched_t matched = bound_before;
    if (!try_match_.try_match(pattern, value, matched))
        return false;
    for (size_t index = 0; index < matched.size(); ++index) {
        if (bound_before[index].has_value())
            matched[index].reset();
    }
    bind_pattern_variables_.bind_pattern_variables(frame_offset, matched);
    return true;
}

// Makes room in bound for every variable of the pattern, and has each one that has a value stand for itself.
FUNCTION_EVALUATOR_TEMPLATE
void FUNCTION_EVALUATOR::collect_bound_variables(const expr* pattern, uint32_t frame_offset, matched_t& bound) {
    if (const expr::var* variable = std::get_if<expr::var>(&pattern->content)) {
        if (bound.size() <= variable->index)
            bound.resize(variable->index + 1);
        const framed_expr itself{pattern, frame_offset};
        const bool has_value = whnf_.whnf(itself) != itself;
        if (has_value)
            bound[variable->index] = itself;
        return;
    }
    for (const expr* arg : std::get<expr::functor>(pattern->content).args)
        collect_bound_variables(arg, frame_offset, bound);
}

#undef FUNCTION_EVALUATOR
#undef FUNCTION_EVALUATOR_TEMPLATE

#endif
