#ifndef IMPORT_FUNCTIONS_FROM_FILE_HPP
#define IMPORT_FUNCTIONS_FROM_FILE_HPP

#include <cstdint>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include "../generated/CHCLexer.h"
#include "../generated/CHCParser.h"
#include "../hpp/functions_visitor.hpp"

template<typename IMakeFunctor, typename IMakeVar, typename IPushFunctionCase>
void import_functions_from_file(
    const std::string& path,
    IMakeFunctor& make_functor,
    IMakeVar& make_var,
    IPushFunctionCase& out,
    std::map<std::string, uint32_t>& functor_map,
    uint32_t& next_functor_id) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open function file: " + path);
    antlr4::ANTLRInputStream stream(file);
    CHCLexer lexer(&stream);
    antlr4::CommonTokenStream tokens(&lexer);
    CHCParser parser(&tokens);
    parser.removeErrorListeners();
    auto* functions_ctx = parser.functions();
    if (parser.getNumberOfSyntaxErrors() > 0)
        throw std::runtime_error("parse error in function file: " + path);
    functions_visitor fv(make_functor, make_var, out, functor_map, next_functor_id);
    fv.visitFunctions(functions_ctx);
}

#endif
