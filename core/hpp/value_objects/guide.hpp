#ifndef GUIDE_HPP
#define GUIDE_HPP

#include <compare>
#include <cstdint>
#include <vector>
#include "value_objects/expr.hpp"

// One line of a guide file: take a goal of this shape next, if goals of the companions' shapes are there too. The
// variables of all the patterns together are numbered from zero to var_count.
struct guide {
    const expr* goal;
    std::vector<const expr*> companions;
    uint32_t var_count;
    auto operator<=>(const guide&) const = default;
};

#endif
