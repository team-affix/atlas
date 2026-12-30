#ifndef IMPORT_GUIDES_FROM_FILE_HPP
#define IMPORT_GUIDES_FROM_FILE_HPP

#include <cstdint>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include "../generated/CHCLexer.h"
#include "../generated/CHCParser.h"
#include "../hpp/guides_visitor.hpp"

template<typename IMakeFunctor, typename IMakeVar, typename IPushGuide>
void import_guides_from_file(
    const std::string& path,
    IMakeFunctor& make_functor,
    IMakeVar& make_var,
    IPushGuide& out,
    std::map<std::string, uint32_t>& functor_map,
    uint32_t& next_functor_id) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open guide file: " + path);

    antlr4::ANTLRInputStream stream(file);
    CHCLexer lexer(&stream);
    antlr4::CommonTokenStream tokens(&lexer);
    CHCParser parser(&tokens);
    parser.removeErrorListeners();

    auto* guides_ctx = parser.guides();
    if (parser.getNumberOfSyntaxErrors() > 0)
        throw std::runtime_error("parse error in guide file: " + path);

    guides_visitor gv(make_functor, make_var, out, functor_map, next_functor_id);
    gv.visitGuides(guides_ctx);
}

#endif
