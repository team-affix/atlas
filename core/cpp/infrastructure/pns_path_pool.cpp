#include "infrastructure/pns_path_pool.hpp"

pns_path_pool::pns_path_pool()
    : paths_() {}

const pns_path* pns_path_pool::find_path(const pns_path* parent, const resolution_lineage* resolution) const {
    const auto it = paths_.find(pns_path{parent, resolution, child_depth(parent)});
    if (it == paths_.end())
        return nullptr;
    return &*it;
}

const pns_path* pns_path_pool::intern_path(const pns_path* parent, const resolution_lineage* resolution) {
    return &*paths_.insert(pns_path{parent, resolution, child_depth(parent)}).first;
}

size_t pns_path_pool::child_depth(const pns_path* parent) {
    if (parent == nullptr)
        return 1;
    return parent->depth + 1;
}
