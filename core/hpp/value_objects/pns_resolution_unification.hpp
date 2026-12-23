#ifndef PNS_RESOLUTION_UNIFICATION_HPP
#define PNS_RESOLUTION_UNIFICATION_HPP

#include <compare>
#include "value_objects/framed_expr.hpp"

// The goal a resolution resolved and the head it resolved the goal with.
struct pns_resolution_unification {
    framed_expr goal;
    framed_expr head;
    auto operator<=>(const pns_resolution_unification&) const = default;
};

#endif
