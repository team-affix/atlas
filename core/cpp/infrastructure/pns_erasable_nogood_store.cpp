#include "infrastructure/pns_erasable_nogood_store.hpp"

pns_erasable_nogood_store::pns_erasable_nogood_store()
    : nogoods_() {}

void pns_erasable_nogood_store::insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set) {
    DEBUG_ASSERT(nogood != nullptr);
    const bool inserted = nogoods_.insert({nogood, std::move(conflict_set)}).second;
    DEBUG_ASSERT(inserted);
}

const pns_conflict_set* pns_erasable_nogood_store::find_nogood(const pns_path* path) const {
    const auto it = nogoods_.find(path);
    if (it == nogoods_.end())
        return nullptr;
    return &it->second;
}

void pns_erasable_nogood_store::erase_nogood(const pns_path* path) {
    nogoods_.erase(path);
}
