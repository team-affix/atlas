#ifndef PNS_NOGOOD_CHILD_HPP
#define PNS_NOGOOD_CHILD_HPP

#include <compare>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// A candidate resolution whose child path from the current one is a nogood, and that child path.
struct pns_nogood_child {
    const resolution_lineage* resolution;
    const pns_path* node;
    auto operator<=>(const pns_nogood_child&) const = default;
};

#endif
