#ifndef PNS_REPLACEABLE_NOGOOD_STORE_HPP
#define PNS_REPLACEABLE_NOGOOD_STORE_HPP

#include <unordered_map>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

// Remembers, for the whole run, each path found to fail together with the conflict set it was learned from. A path
// found to fail again replaces what was remembered for it.
struct pns_replaceable_nogood_store {
    pns_replaceable_nogood_store();
    void insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set);
    const pns_conflict_set* find_nogood(const pns_path* path) const;

private:
    using map_t = std::unordered_map<const pns_path*, pns_conflict_set>;

    map_t nogoods_;
};

#endif
