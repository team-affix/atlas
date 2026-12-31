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
// A = B if the two unify, and P := C if the call C gives a result that P unifies with. T =.. L holds if T is a
// functor and L unifies with the list of its name and arguments, or if T is an unbound variable and L is the list of
// a name and arguments, and then T is bound to the functor they make.
//
// The first line of the function whose head matches the call and whose guard holds decides the call: it gives that
// line's result if the line's steps all hold, and nothing otherwise. Each line tried gets a frame of its own. A call
// no line decides gives nothing.
//
// Unifying binds variables, also ones the caller passed in. What a condition bound stays bound for the conditions
// after it. It is taken back when a list of conditions does not hold as a whole, and after a !C whether C held or not.
template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, typename IBindPatternVariables,
         typename IWhnf, typename IMakeFunctor, typename IMakeVar, typename ITryUnify, typename ICountBindings,
         typename ITrimBindings>
struct function_evaluator {
    function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables, IWhnf& whnf,
                       IMakeFunctor& make_functor, IMakeVar& make_var, ITryUnify& try_unify,
                       const ICountBindings& count_bindings, ITrimBindings& trim_bindings);
    bool holds(const expr* condition, uint32_t frame_offset);
    bool holds_all(const std::vector<const expr*>& conditions, uint32_t frame_offset);

private:
    using matched_t = std::vector<std::optional<framed_expr>>;

    std::optional<framed_expr> call(const expr* called, uint32_t frame_offset);
    bool decompose(const expr* decomposed, const expr* list, uint32_t frame_offset);
    bool compose(framed_expr composed, const expr* list, uint32_t frame_offset);

    const IListFunctionCases& list_function_cases_;
    const ITryMatch& try_match_;
    IBumpFrame& bump_frame_;
    IBindPatternVariables& bind_pattern_variables_;
    IWhnf& whnf_;
    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
    ITryUnify& try_unify_;
    const ICountBindings& count_bindings_;
    ITrimBindings& trim_bindings_;
};

#define FUNCTION_EVALUATOR_TEMPLATE \
    template<typename IListFunctionCases, typename ITryMatch, typename IBumpFrame, \
             typename IBindPatternVariables, typename IWhnf, typename IMakeFunctor, typename IMakeVar, \
             typename ITryUnify, typename ICountBindings, typename ITrimBindings>
#define FUNCTION_EVALUATOR \
    function_evaluator<IListFunctionCases, ITryMatch, IBumpFrame, IBindPatternVariables, IWhnf, IMakeFunctor, \
                       IMakeVar, ITryUnify, ICountBindings, ITrimBindings>

FUNCTION_EVALUATOR_TEMPLATE
FUNCTION_EVALUATOR::function_evaluator(const IListFunctionCases& list_function_cases, const ITryMatch& try_match,
                                       IBumpFrame& bump_frame, IBindPatternVariables& bind_pattern_variables,
                                       IWhnf& whnf, IMakeFunctor& make_functor, IMakeVar& make_var,
                                       ITryUnify& try_unify, const ICountBindings& count_bindings,
                                       ITrimBindings& trim_bindings)
    : list_function_cases_(list_function_cases)
    , try_match_(try_match)
    , bump_frame_(bump_frame)
    , bind_pattern_variables_(bind_pattern_variables)
    , whnf_(whnf)
    , make_functor_(make_functor)
    , make_var_(make_var)
    , try_unify_(try_unify)
    , count_bindings_(count_bindings)
    , trim_bindings_(trim_bindings) {}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::holds(const expr* condition, uint32_t frame_offset) {
    const expr::functor& functor = std::get<expr::functor>(condition->content);
    if (functor.id == k_is_variable_functor_id) {
        const framed_expr bound = whnf_.whnf({functor.args[0], frame_offset});
        return std::holds_alternative<expr::var>(bound.skeleton->content);
    }
    if (functor.id == k_not_functor_id) {
        const size_t binding_count_before = count_bindings_.count_bindings();
        const bool negated_held = holds(functor.args[0], frame_offset);
        trim_bindings_.trim_bindings(binding_count_before);
        return !negated_held;
    }
    if (functor.id == k_unify_functor_id)
        return try_unify_.try_unify({functor.args[0], frame_offset}, {functor.args[1], frame_offset});
    if (functor.id == k_decompose_functor_id)
        return decompose(functor.args[0], functor.args[1], frame_offset);
    DEBUG_ASSERT(functor.id == k_call_functor_id);
    const std::optional<framed_expr> result = call(functor.args[1], frame_offset);
    if (!result.has_value())
        return false;
    return try_unify_.try_unify({functor.args[0], frame_offset}, result.value());
}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::holds_all(const std::vector<const expr*>& conditions, uint32_t frame_offset) {
    const size_t binding_count_before = count_bindings_.count_bindings();
    for (const expr* condition : conditions) {
        if (holds(condition, frame_offset))
            continue;
        trim_bindings_.trim_bindings(binding_count_before);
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
        const size_t binding_count_before = count_bindings_.count_bindings();
        const uint32_t case_frame_offset = bump_frame_.bump(tried.var_count);
        bind_pattern_variables_.bind_pattern_variables(case_frame_offset, matched);
        if (!holds_all(tried.guard, case_frame_offset))
            continue;
        if (!holds_all(tried.steps, case_frame_offset)) {
            trim_bindings_.trim_bindings(binding_count_before);
            return std::nullopt;
        }
        return framed_expr{tried.result, case_frame_offset};
    }
    return std::nullopt;
}

FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::decompose(const expr* decomposed, const expr* list, uint32_t frame_offset) {
    const framed_expr bound = whnf_.whnf({decomposed, frame_offset});
    const expr::functor* functor = std::get_if<expr::functor>(&bound.skeleton->content);
    if (functor == nullptr)
        return compose(bound, list, frame_offset);
    const expr* name_and_args = make_functor_.make_functor(k_nil_functor_id, {});
    for (size_t i = functor->args.size(); i > 0; --i)
        name_and_args = make_functor_.make_functor(k_cons_functor_id, {functor->args[i - 1], name_and_args});
    const expr* name = make_functor_.make_functor(functor->id, {});
    name_and_args = make_functor_.make_functor(k_cons_functor_id, {name, name_and_args});
    return try_unify_.try_unify({list, frame_offset}, {name_and_args, bound.frame_offset});
}

// Binds the unbound variable to the functor that the list names: its first element must be a name, a functor without
// arguments, and the rest must be a list that ends. The arguments may come from different frames, so the functor is
// made over new variables in a frame of its own, and each of them is bound to its argument.
FUNCTION_EVALUATOR_TEMPLATE
bool FUNCTION_EVALUATOR::compose(framed_expr composed, const expr* list, uint32_t frame_offset) {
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
    const expr* made = make_functor_.make_functor(name_functor->id, arg_variables);
    return try_unify_.try_unify(composed, {made, composed_frame_offset});
}

#undef FUNCTION_EVALUATOR
#undef FUNCTION_EVALUATOR_TEMPLATE

#endif
