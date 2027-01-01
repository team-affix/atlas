#ifndef EXPR_VAR_COUNTER_HPP
#define EXPR_VAR_COUNTER_HPP

#include <cstdint>
#include "value_objects/expr.hpp"

// Counts the variables an expression needs room for: one more than its highest variable index, or zero without any.
struct expr_var_counter {
    uint32_t count_vars(const expr* e) const;
};

#endif
