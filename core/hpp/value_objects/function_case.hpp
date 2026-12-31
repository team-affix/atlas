#ifndef FUNCTION_CASE_HPP
#define FUNCTION_CASE_HPP

#include <compare>
#include <cstdint>
#include <vector>
#include "value_objects/expr.hpp"

// One line of a function file. A call that matches the head and meets the guard is decided by this line: if its
// steps all hold the call gives the result, and otherwise it gives nothing. The variables of the whole line are
// numbered from zero to var_count.
struct function_case {
    const expr* head;
    std::vector<const expr*> guard;
    std::vector<const expr*> steps;
    const expr* result;
    uint32_t var_count;
    auto operator<=>(const function_case&) const = default;
};

#endif
