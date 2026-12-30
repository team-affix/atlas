#ifndef GUIDES_VISITOR_HPP
#define GUIDES_VISITOR_HPP

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include "../generated/CHCBaseVisitor.h"
#include "../hpp/guide_visitor.hpp"

// Reads a guide file, pushing its guides in the order they are written.
template<typename IMakeFunctor, typename IMakeVar, typename IPushGuide>
struct guides_visitor : public CHCBaseVisitor {
    guides_visitor(IMakeFunctor&, IMakeVar&, IPushGuide&,
                   std::map<std::string, uint32_t>&, uint32_t&);
    antlrcpp::Any visitGuides(CHCParser::GuidesContext*) override;

private:
    IMakeFunctor& make_functor;
    IMakeVar& make_var;
    IPushGuide& out;
    std::map<std::string, uint32_t>& functor_map;
    uint32_t& next_functor_id;
};

template<typename IMF, typename IMV, typename IPG>
guides_visitor<IMF,IMV,IPG>::guides_visitor(IMF& make_functor, IMV& make_var,
                                            IPG& out,
                                            std::map<std::string, uint32_t>& functor_map,
                                            uint32_t& next_functor_id)
    : make_functor(make_functor),
      make_var(make_var),
      out(out),
      functor_map(functor_map),
      next_functor_id(next_functor_id) {}

template<typename IMF, typename IMV, typename IPG>
antlrcpp::Any guides_visitor<IMF,IMV,IPG>::visitGuides(CHCParser::GuidesContext* ctx) {
    guide_visitor gv(make_functor, make_var, functor_map, next_functor_id);
    for (auto* guide_ctx : ctx->guide())
        out.push(std::any_cast<guide>(gv.visitGuide(guide_ctx)));
    return antlrcpp::Any();
}

#endif
