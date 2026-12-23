#ifndef PNS_CLASH_HPP
#define PNS_CLASH_HPP

#include <compare>
#include "value_objects/framed_expr.hpp"

// A candidate eliminated by unification: its goal and its head, which do not unify under the shared bindings.
struct pns_clash {
    framed_expr goal;
    framed_expr head;
    auto operator<=>(const pns_clash&) const = default;
};

#endif
