#ifndef FUNCTION_VISITOR_HPP
#define FUNCTION_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/expr_visitor.hpp"
#include "../hpp/function_body_visitor.hpp"
#include "value_objects/function_case.hpp"
#include "infrastructure/non_backtracking_var_sequencer.hpp"

// Reads one line of a function file. Its variables are its own, numbered from zero, and each _ is a new one.
template<typename IMakeFunctor, typename IMakeVar>
struct function_visitor : public CHCBaseVisitor {
    function_visitor(IMakeFunctor&, IMakeVar&,
                     std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitFunction(CHCParser::FunctionContext*) override;
private:
    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
    std::map<std::string, uint32_t>& functor_map_;
    uint32_t& next_functor_id_;
};

#define FUNCTION_VISITOR_TEMPLATE template<typename IMakeFunctor, typename IMakeVar>
#define FUNCTION_VISITOR          function_visitor<IMakeFunctor, IMakeVar>

FUNCTION_VISITOR_TEMPLATE
FUNCTION_VISITOR::function_visitor(IMakeFunctor& make_functor, IMakeVar& make_var,
                                   std::map<std::string, uint32_t>& functor_map,
                                   uint32_t& next_functor_id)
    : make_functor_(make_functor)
    , make_var_(make_var)
    , functor_map_(functor_map)
    , next_functor_id_(next_functor_id) {}

// The guard is whatever follows the bar and the steps whatever follows the arrow, so the two are told apart by which
// of them was written.
FUNCTION_VISITOR_TEMPLATE
antlrcpp::Any FUNCTION_VISITOR::visitFunction(CHCParser::FunctionContext* ctx) {
    std::map<std::string, uint32_t> var_map;
    non_backtracking_var_sequencer local_seq(0);
    expr_visitor ev(make_functor_, make_var_, local_seq, var_map, functor_map_, next_functor_id_);
    const expr* head = std::any_cast<const expr*>(ev.visit(ctx->functor()));
    function_body_visitor bv(make_functor_, make_var_, local_seq, var_map, functor_map_, next_functor_id_);
    std::vector<const expr*> guard;
    std::vector<const expr*> steps;
    const bool guarded = ctx->BAR() != nullptr;
    const bool stepped = ctx->ARROW() != nullptr;
    if (guarded)
        guard = std::any_cast<std::vector<const expr*>>(bv.visitFunctionBody(ctx->functionBody(0)));
    if (stepped)
        steps = std::any_cast<std::vector<const expr*>>(bv.visitFunctionBody(ctx->functionBody(guarded ? 1 : 0)));
    const expr* result = std::any_cast<const expr*>(bv.visitFunctionResult(ctx->functionResult()));
    return function_case{.head = head, .guard = std::move(guard), .steps = std::move(steps), .result = result,
                         .var_count = local_seq.peek()};
}

#undef FUNCTION_VISITOR
#undef FUNCTION_VISITOR_TEMPLATE

#endif
