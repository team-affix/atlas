#ifndef PNS_LINKED_PATH_POOL_HPP
#define PNS_LINKED_PATH_POOL_HPP

#include <unordered_map>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_path_hash.hpp"
#include "value_objects/pns_path_links.hpp"
#include "debug_assert.hpp"

// Interns path nodes like pns_path_pool, and also links each node to its children, so the nodes below one can be
// reached from it and erased. Children of the root are not linked: the root is never a nogood, so nothing below it is
// erased as a whole. A node keeps its pointer until it is erased; erasing a node does not unlink it from its parent,
// so a node's children are erased together and then detached from it.
struct pns_linked_path_pool {
    pns_linked_path_pool();
    const pns_path* find_path(const pns_path* parent, const resolution_lineage* resolution) const;
    const pns_path* intern_path(const pns_path* parent, const resolution_lineage* resolution);
    const pns_path* find_first_child(const pns_path* path) const;
    const pns_path* find_next_sibling(const pns_path* path) const;
    void erase_path(const pns_path* path);
    void detach_children(const pns_path* path);

private:
    using map_t = std::unordered_map<pns_path, pns_path_links, pns_path_hash>;

    static size_t child_depth(const pns_path* parent);

    map_t paths_;
};

#endif
