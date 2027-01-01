#ifndef FUNCTIONS_VISITOR_HPP
#define FUNCTIONS_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/function_visitor.hpp"

// Reads a function file, pushing its lines in the order they are written.
template<typename IMakeFunctor, typename IMakeVar, typename IPushFunctionCase>
struct functions_visitor : public CHCBaseVisitor {
    functions_visitor(IMakeFunctor&, IMakeVar&, IPushFunctionCase&,
                      std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitFunctions(CHCParser::FunctionsContext*) override;
private:
    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
    IPushFunctionCase& out_;
    std::map<std::string, uint32_t>& functor_map_;
    uint32_t& next_functor_id_;
};

#define FUNCTIONS_VISITOR_TEMPLATE template<typename IMakeFunctor, typename IMakeVar, typename IPushFunctionCase>
#define FUNCTIONS_VISITOR          functions_visitor<IMakeFunctor, IMakeVar, IPushFunctionCase>

FUNCTIONS_VISITOR_TEMPLATE
FUNCTIONS_VISITOR::functions_visitor(IMakeFunctor& make_functor, IMakeVar& make_var,
                                     IPushFunctionCase& out,
                                     std::map<std::string, uint32_t>& functor_map,
                                     uint32_t& next_functor_id)
    : make_functor_(make_functor)
    , make_var_(make_var)
    , out_(out)
    , functor_map_(functor_map)
    , next_functor_id_(next_functor_id) {}

FUNCTIONS_VISITOR_TEMPLATE
antlrcpp::Any FUNCTIONS_VISITOR::visitFunctions(CHCParser::FunctionsContext* ctx) {
    function_visitor fv(make_functor_, make_var_, functor_map_, next_functor_id_);
    for (auto* function_ctx : ctx->function())
        out_.push(std::any_cast<function_case>(fv.visitFunction(function_ctx)));
    return antlrcpp::Any();
}

#undef FUNCTIONS_VISITOR
#undef FUNCTIONS_VISITOR_TEMPLATE

#endif
