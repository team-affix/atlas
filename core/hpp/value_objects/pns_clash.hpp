#ifndef PNS_CLASH_HPP
#define PNS_CLASH_HPP

#include <compare>
#include "value_objects/framed_expr.hpp"
#include "value_objects/pns_path.hpp"

// A candidate eliminated by unification: its goal and its head, which do not unify under the shared bindings made
// up to the path node the search was at.
struct pns_clash {
    framed_expr goal;
    framed_expr head;
    const pns_path* node;
    auto operator<=>(const pns_clash&) const = default;
};

#endif
