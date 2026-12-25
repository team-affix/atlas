#ifndef PNS_PATH_LINKS_HPP
#define PNS_PATH_LINKS_HPP

#include <compare>
#include "value_objects/pns_path.hpp"

// A path node's links into its parent's list of children: its own first child and the parent's next child after it.
struct pns_path_links {
    const pns_path* first_child;
    const pns_path* next_sibling;
    auto operator<=>(const pns_path_links&) const = default;
};

#endif
