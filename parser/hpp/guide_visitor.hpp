#ifndef GUIDE_VISITOR_HPP
#define GUIDE_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/expr_visitor.hpp"
#include "../hpp/body_visitor.hpp"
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

    const expr* goal = std::any_cast<const expr*>(ev.visitExpr(ctx->expr()));

    auto* companions_ctx = ctx->body();
    if (companions_ctx == nullptr) return guide{.goal = goal, .companions = {}, .var_count = local_seq.peek()};

    body_visitor bv(make_functor, make_var, local_seq, var_map, functor_map, next_functor_id);
    auto companions = std::any_cast<std::vector<const expr*>>(bv.visitBody(companions_ctx));
    return guide{.goal = goal, .companions = std::move(companions), .var_count = local_seq.peek()};
}

#endif
