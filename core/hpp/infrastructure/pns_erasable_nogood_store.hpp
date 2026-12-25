#ifndef PNS_ERASABLE_NOGOOD_STORE_HPP
#define PNS_ERASABLE_NOGOOD_STORE_HPP

#include <unordered_map>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Remembers each path known to fail together with the conflict set it was learned from, like pns_nogood_store, until
// the path is erased. Erasing a path that holds no nogood does nothing.
struct pns_erasable_nogood_store {
    pns_erasable_nogood_store();
    void insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set);
    const pns_conflict_set* find_nogood(const pns_path* path) const;
    void erase_nogood(const pns_path* path);

private:
    using map_t = std::unordered_map<const pns_path*, pns_conflict_set>;

    map_t nogoods_;
};

#endif
