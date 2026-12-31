#ifndef GUIDE_VISITOR_HPP
#define GUIDE_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/expr_visitor.hpp"
#include "../hpp/function_body_visitor.hpp"
#include "value_objects/guide.hpp"
#include "infrastructure/non_backtracking_var_sequencer.hpp"

// Reads one line of a guide file. Its variables are its own, numbered from zero, and each _ is a new one.
template<typename IMakeFunctor, typename IMakeVar>
struct guide_visitor : public CHCBaseVisitor {
    guide_visitor(IMakeFunctor&, IMakeVar&,
                  std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitGuide(CHCParser::GuideContext*) override;

private:
    IMakeFunctor& make_functor;
    IMakeVar& make_var;
    std::map<std::string, uint32_t>& functor_map;
    uint32_t& next_functor_id;
};

template<typename IMF, typename IMV>
guide_visitor<IMF,IMV>::guide_visitor(IMF& make_functor, IMV& make_var,
                                      std::map<std::string, uint32_t>& functor_map,
                                      uint32_t& next_functor_id)
    : make_functor(make_functor),
      make_var(make_var),
      functor_map(functor_map),
      next_functor_id(next_functor_id) {}

template<typename IMF, typename IMV>
antlrcpp::Any guide_visitor<IMF,IMV>::visitGuide(CHCParser::GuideContext* ctx) {
    std::map<std::string, uint32_t> var_map;
    non_backtracking_var_sequencer local_seq(0);
    expr_visitor ev(make_functor, make_var, local_seq, var_map, functor_map, next_functor_id);

    const std::vector<CHCParser::ExprContext*> patterns = ctx->expr();
    const expr* goal = std::any_cast<const expr*>(ev.visitExpr(patterns.front()));
    std::vector<const expr*> companions;
    for (size_t i = 1; i < patterns.size(); ++i)
        companions.push_back(std::any_cast<const expr*>(ev.visitExpr(patterns[i])));
    std::vector<const expr*> guard;
    if (ctx->functionBody() != nullptr) {
        function_body_visitor bv(make_functor, make_var, local_seq, var_map, functor_map, next_functor_id);
        guard = std::any_cast<std::vector<const expr*>>(bv.visitFunctionBody(ctx->functionBody()));
    }
    return guide{.goal = goal, .companions = std::move(companions), .guard = std::move(guard),
                 .var_count = local_seq.peek()};
}

#endif
