#ifndef PNS_PATH_HPP
#define PNS_PATH_HPP

#include <compare>
#include "value_objects/lineage.hpp"

// One interned step of a search path: the path before it and the resolution taken there. Equal paths are interned to
// one pointer, and nullptr is the empty path at the root.
struct pns_path {
    const pns_path* parent;
    const resolution_lineage* resolution;
    auto operator<=>(const pns_path&) const = default;
};

#endif
