#ifndef PNS_PATH_HPP
#define PNS_PATH_HPP

#include <compare>
#include <cstddef>
#include "value_objects/lineage.hpp"

// One interned step of a search path: the path before it, the resolution taken there, and how many steps the path
// has. Equal paths are interned to one pointer, and nullptr is the empty path at the root, of depth 0.
struct pns_path {
    const pns_path* parent;
    const resolution_lineage* resolution;
    size_t depth;
    auto operator<=>(const pns_path&) const = default;
};

#endif
