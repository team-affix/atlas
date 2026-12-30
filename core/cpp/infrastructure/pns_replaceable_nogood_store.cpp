#include "infrastructure/pns_replaceable_nogood_store.hpp"
#include <utility>
#include "debug_assert.hpp"

pns_replaceable_nogood_store::pns_replaceable_nogood_store()
    : nogoods_() {}

void pns_replaceable_nogood_store::insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set) {
    DEBUG_ASSERT(nogood != nullptr);
    nogoods_.insert_or_assign(nogood, std::move(conflict_set));
}

const pns_conflict_set* pns_replaceable_nogood_store::find_nogood(const pns_path* path) const {
    const auto it = nogoods_.find(path);
    if (it == nogoods_.end())
        return nullptr;
    return &it->second;
}
