#ifndef PNS_PATH_POOL_HPP
#define PNS_PATH_POOL_HPP

#include <unordered_set>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_path_hash.hpp"

// Interns path nodes, so equal paths share one pointer for the whole run. find_path looks a child up without
// interning it.
struct pns_path_pool {
    pns_path_pool();
    const pns_path* find_path(const pns_path* parent, const resolution_lineage* resolution) const;
    const pns_path* intern_path(const pns_path* parent, const resolution_lineage* resolution);

private:
    using set_t = std::unordered_set<pns_path, pns_path_hash>;

    static size_t child_depth(const pns_path* parent);

    set_t paths_;
};

#endif
