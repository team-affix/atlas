#ifndef PNS_CLASH_HPP
#define PNS_CLASH_HPP

#include <compare>
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"

// A candidate eliminated by unification: the goal and head it would have unified, which do not unify under the shared
// bindings made up to the path node the search was at.
struct pns_clash {
    pns_resolution_unification unification;
    const pns_path* node;
    auto operator<=>(const pns_clash&) const = default;
};

#endif
