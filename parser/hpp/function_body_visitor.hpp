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

// Reads the conditions of a guard or a body, each as an expr: a call as it is written, and ?X, !C, A = B and T =.. L
// as the built-in functors. A variable asked about with ? must have been written before, or the line is refused.
// A variable first written under a ! is forgotten after it.
template<typename IMakeFunctor, typename IMakeVar, typename IVarSequencer>
struct function_body_visitor : public CHCBaseVisitor {
    function_body_visitor(IMakeFunctor&, IMakeVar&, IVarSequencer&,
                          std::map<std::string, uint32_t>&, std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitFunctionBody(CHCParser::FunctionBodyContext*) override;
private:
    antlrcpp::Any visitCondition(CHCParser::ConditionContext*) override;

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
antlrcpp::Any FUNCTION_BODY_VISITOR::visitCondition(CHCParser::ConditionContext* ctx) {
    if (ctx->NOT() != nullptr) {
        const std::map<std::string, uint32_t> valued_before = var_map_;
        const expr* negated = std::any_cast<const expr*>(visitCondition(ctx->condition()));
        var_map_ = valued_before;
        return (const expr*)make_functor_.make_functor(k_not_functor_id, {negated});
    }
    expr_visitor ev(make_functor_, make_var_, var_seq_, var_map_, functor_map_, next_functor_id_);
    if (ctx->IS_VARIABLE() != nullptr) {
        const uint32_t var_count_before = var_seq_.peek();
        const expr* asked = std::any_cast<const expr*>(ev.visit(ctx->expr(0)));
        const bool made_variable = var_seq_.peek() != var_count_before;
        if (made_variable)
            throw std::runtime_error("a variable was not written before in: ?" + ctx->expr(0)->getText());
        return (const expr*)make_functor_.make_functor(k_is_variable_functor_id, {asked});
    }
    if (ctx->DECOMPOSE() != nullptr || ctx->UNIFY() != nullptr) {
        const expr* left = std::any_cast<const expr*>(ev.visit(ctx->expr(0)));
        const expr* right = std::any_cast<const expr*>(ev.visit(ctx->expr(1)));
        const uint32_t functor_id = ctx->UNIFY() != nullptr ? k_unify_functor_id : k_decompose_functor_id;
        return (const expr*)make_functor_.make_functor(functor_id, {left, right});
    }
    if (ctx->functor() != nullptr)
        return ev.visit(ctx->functor());
    return visitCondition(ctx->condition());
}

#undef FUNCTION_BODY_VISITOR
#undef FUNCTION_BODY_VISITOR_TEMPLATE

#endif
