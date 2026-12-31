#ifndef FUNCTION_BODY_VISITOR_HPP
#define FUNCTION_BODY_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/expr_visitor.hpp"
#include "infrastructure/functor_names.hpp"
#include "value_objects/expr.hpp"

// Reads the conditions of a guard or the steps of a line, each as an expr: ?X, !C, T =.. L and P := C as the built-in
// functors. It also reads the result of a line. A variable must have a value where it is used: only the pattern of
// := and one side of =.. give new ones a value, and what they give under a ! is forgotten after it. Of a =.., either
// the list has new variables, which taking the left side apart gives a value, or the left side is a new variable,
// which the list builds a value for.
template<typename IMakeFunctor, typename IMakeVar, typename IVarSequencer>
struct function_body_visitor : public CHCBaseVisitor {
    function_body_visitor(IMakeFunctor&, IMakeVar&, IVarSequencer&,
                          std::map<std::string, uint32_t>&, std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitFunctionBody(CHCParser::FunctionBodyContext*) override;
    antlrcpp::Any visitFunctionResult(CHCParser::FunctionResultContext*) override;
private:
    antlrcpp::Any visitCondition(CHCParser::ConditionContext*) override;
    const expr* visit_valued(antlr4::tree::ParseTree*);

    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
    IVarSequencer& var_seq_;
    std::map<std::string, uint32_t>& var_map_;
    std::map<std::string, uint32_t>& functor_map_;
    uint32_t& next_functor_id_;
};

#define FUNCTION_BODY_VISITOR_TEMPLATE template<typename IMakeFunctor, typename IMakeVar, typename IVarSequencer>
#define FUNCTION_BODY_VISITOR          function_body_visitor<IMakeFunctor, IMakeVar, IVarSequencer>

FUNCTION_BODY_VISITOR_TEMPLATE
FUNCTION_BODY_VISITOR::function_body_visitor(IMakeFunctor& make_functor, IMakeVar& make_var, IVarSequencer& var_seq,
                                             std::map<std::string, uint32_t>& var_map,
                                             std::map<std::string, uint32_t>& functor_map,
                                             uint32_t& next_functor_id)
    : make_functor_(make_functor)
    , make_var_(make_var)
    , var_seq_(var_seq)
    , var_map_(var_map)
    , functor_map_(functor_map)
    , next_functor_id_(next_functor_id) {}

FUNCTION_BODY_VISITOR_TEMPLATE
antlrcpp::Any FUNCTION_BODY_VISITOR::visitFunctionBody(CHCParser::FunctionBodyContext* ctx) {
    std::vector<const expr*> conditions;
    for (auto* condition_ctx : ctx->condition())
        conditions.push_back(std::any_cast<const expr*>(visitCondition(condition_ctx)));
    return conditions;
}

FUNCTION_BODY_VISITOR_TEMPLATE
antlrcpp::Any FUNCTION_BODY_VISITOR::visitFunctionResult(CHCParser::FunctionResultContext* ctx) {
    return visit_valued(ctx->expr());
}

FUNCTION_BODY_VISITOR_TEMPLATE
antlrcpp::Any FUNCTION_BODY_VISITOR::visitCondition(CHCParser::ConditionContext* ctx) {
    if (ctx->NOT() != nullptr) {
        const std::map<std::string, uint32_t> valued_before = var_map_;
        const expr* negated = std::any_cast<const expr*>(visitCondition(ctx->condition()));
        var_map_ = valued_before;
        return (const expr*)make_functor_.make_functor(k_not_functor_id, {negated});
    }
    if (ctx->IS_VARIABLE() != nullptr)
        return (const expr*)make_functor_.make_functor(k_is_variable_functor_id, {visit_valued(ctx->expr(0))});
    if (ctx->DECOMPOSE() != nullptr) {
        const std::map<std::string, uint32_t> valued_before = var_map_;
        const uint32_t var_count_before = var_seq_.peek();
        expr_visitor ev(make_functor_, make_var_, var_seq_, var_map_, functor_map_, next_functor_id_);
        const expr* decomposed = std::any_cast<const expr*>(ev.visit(ctx->expr(0)));
        const bool composes = var_seq_.peek() != var_count_before;
        if (!composes) {
            const expr* list = std::any_cast<const expr*>(ev.visit(ctx->expr(1)));
            return (const expr*)make_functor_.make_functor(k_decompose_functor_id, {decomposed, list});
        }
        const bool new_variable = std::holds_alternative<expr::var>(decomposed->content);
        if (!new_variable)
            throw std::runtime_error("a variable has no value in: " + ctx->expr(0)->getText());
        const std::map<std::string, uint32_t> valued_after = var_map_;
        var_map_ = valued_before;
        const expr* list = visit_valued(ctx->expr(1));
        var_map_ = valued_after;
        return (const expr*)make_functor_.make_functor(k_decompose_functor_id, {decomposed, list});
    }
    if (ctx->CALL() != nullptr) {
        const expr* called = visit_valued(ctx->functor());
        expr_visitor ev(make_functor_, make_var_, var_seq_, var_map_, functor_map_, next_functor_id_);
        const expr* pattern = std::any_cast<const expr*>(ev.visit(ctx->expr(0)));
        return (const expr*)make_functor_.make_functor(k_call_functor_id, {pattern, called});
    }
    return visitCondition(ctx->condition());
}

// Reads an expr whose variables must all have a value already, so reading it may not make a new one.
FUNCTION_BODY_VISITOR_TEMPLATE
const expr* FUNCTION_BODY_VISITOR::visit_valued(antlr4::tree::ParseTree* tree) {
    const uint32_t var_count_before = var_seq_.peek();
    expr_visitor ev(make_functor_, make_var_, var_seq_, var_map_, functor_map_, next_functor_id_);
    const expr* read = std::any_cast<const expr*>(ev.visit(tree));
    const bool made_variable = var_seq_.peek() != var_count_before;
    if (made_variable)
        throw std::runtime_error("a variable has no value in: " + tree->getText());
    return read;
}

#undef FUNCTION_BODY_VISITOR
#undef FUNCTION_BODY_VISITOR_TEMPLATE

#endif
