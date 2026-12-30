#ifndef PNS_TABLE_READ_HPP
#define PNS_TABLE_READ_HPP

#include <compare>
#include <cstddef>
#include "value_objects/expr.hpp"

// A table, named by its call, and how many answers it held when it was read. Tables only gain answers, so a
// conclusion drawn from reading one stands for as long as the table still holds that many.
struct pns_table_read {
    const expr* call;
    size_t answer_count;
    auto operator<=>(const pns_table_read&) const = default;
};

#endif
