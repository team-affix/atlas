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
// and P := C if the call C gives a result that P matches. T =.. L holds if T is a functor and L matches the list of
// its name and arguments. If T is a variable of the line that has no value yet, it holds if L is the list of a name
// and arguments, and T becomes the functor they make. The first line of the function whose head matches the call and
// whose guard holds decides the call: it gives that line's result if the line's steps all hold, and nothing
// otherwise. Each line tried gets a frame of its own. A call no line decides gives nothing.
template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, typename IBindPatternVariables,
         typename IWhnf, typename IMakeFunctor, typename IMakeVar>
struct function_evaluator {
    function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables, IWhnf& whnf,
                       IMakeFunctor& make_functor, IMakeVar& make_var);
    bool holds(const expr* condition, uint32_t frame_offset);
    bool holds_all(const std::vector<const expr*>& conditions, uint32_t frame_offset);

private:
    using matched_t = std::vector<std::optional<framed_expr>>;

    std::optional<framed_expr> call(const expr* called, uint32_t frame_offset);
    bool decompose(const expr* decomposed, const expr* list, uint32_t frame_offset);
    bool compose(uint32_t composed_index, const expr* list, uint32_t frame_offset);
    bool try_match_pattern(const expr* pattern, framed_expr value, uint32_t frame_offset);
    void collect_bound_variables(const expr* pattern, uint32_t frame_offset, matched_t& bound);

    const IListFunctionCases& list_function_cases_;
    const ITryMatch& try_match_;
    IBumpFrame& bump_frame_;
    IBindPatternVariables& bind_pattern_variables_;
    IWhnf& whnf_;
    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
};

#define FUNCTION_EVALUATOR_TEMPLATE \
    template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, \
             typename IBindPatternVariables, typename IWhnf, typename IMakeFunctor, typename IMakeVar>
#define FUNCTION_EVALUATOR \
    function_evaluator<IListFunctionCases, ITryMatch, IBumpFrame, IBindPatternVariables, IWhnf, IMakeFunctor, \
                       IMakeVar>

FUNCTION_EVALUATOR_TEMPLATE
FUNCTION_EVALUATOR::function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables,
                                       IWhnf& whnf, IMakeFunctor& make_functor, IMakeVar& make_var)
    : list_function_cases_(list_function_cases)
    , try_match_(try_match)
    , bump_frame_(bump_frame)
    , bind_pattern_variables_(bind_pattern_variables)
    , whnf_(whnf)
    , make_functor_(make_functor)
    , make_var_(make_var) {}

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
    const framed_expr own{decomposed, frame_offset};
    const framed_expr bound = whnf_.whnf(own);
    const expr::functor* functor = std::get_if<expr::functor>(&bound.skeleton->content);
    const bool own_variable_without_value = functor == nullptr && bound == own;
    if (own_variable_without_value)
        return compose(std::get<expr::var>(decomposed->content).index, list, frame_offset);
    if (functor == nullptr)
        return false;
    const expr* name_and_args = make_functor_.make_functor(k_nil_functor_id, {});
    for (size_t i = functor->args.size(); i > 0; --i)
        name_and_args = make_functor_.make_functor(k_cons_functor_id, {functor->args[i - 1], name_and_args});
    const expr* name = make_functor_.make_functor(functor->id, {});
    name_and_args = make_functor_.make_functor(k_cons_functor_id, {name, name_and_args});
    return try_match_pattern(list, {name_and_args, bound.frame_offset}, frame_offset);
}

// Gives the line's variable the functor that the list names: its first element must be a name, a functor without
// arguments, and the rest must be a list that ends. The arguments may come from different frames, so the functor is
// made over new variables in a frame of its own, and each of them is bound to its argument.
FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::compose(uint32_t composed_index, const expr* list, uint32_t frame_offset) {
    framed_expr rest = whnf_.whnf({list, frame_offset});
    const expr::functor* cell = std::get_if<expr::functor>(&rest.skeleton->content);
    if (cell == nullptr || cell->id != k_cons_functor_id)
        return false;
    const framed_expr name = whnf_.whnf({cell->args[0], rest.frame_offset});
    const expr::functor* name_functor = std::get_if<expr::functor>(&name.skeleton->content);
    if (name_functor == nullptr || !name_functor->args.empty())
        return false;
    matched_t args;
    std::vector<const expr*> arg_variables;
    while (true) {
        rest = whnf_.whnf({cell->args[1], rest.frame_offset});
        cell = std::get_if<expr::functor>(&rest.skeleton->content);
        if (cell == nullptr)
            return false;
        if (cell->id != k_cons_functor_id)
            break;
        arg_variables.push_back(make_var_.make_var(args.size()));
        args.push_back(framed_expr{cell->args[0], rest.frame_offset});
    }
    if (cell->id != k_nil_functor_id)
        return false;
    const uint32_t composed_frame_offset = bump_frame_.bump(args.size());
    bind_pattern_variables_.bind_pattern_variables(composed_frame_offset, args);
    matched_t composed(composed_index + 1);
    composed[composed_index] = framed_expr{make_functor_.make_functor(name_functor->id, arg_variables),
                                           composed_frame_offset};
    bind_pattern_variables_.bind_pattern_variables(frame_offset, composed);
    return true;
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
