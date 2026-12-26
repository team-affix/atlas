#include "infrastructure/pns_linked_path_pool.hpp"

pns_linked_path_pool::pns_linked_path_pool()
    : paths_() {}

const pns_path* pns_linked_path_pool::find_path(const pns_path* parent, const resolution_lineage* resolution) const {
    const auto it = paths_.find(pns_path{parent, resolution, child_depth(parent)});
    if (it == paths_.end())
        return nullptr;
    return &it->first;
}

const pns_path* pns_linked_path_pool::intern_path(const pns_path* parent, const resolution_lineage* resolution) {
    const auto [it, inserted] =
        paths_.try_emplace(pns_path{parent, resolution, child_depth(parent)}, pns_path_links{nullptr, nullptr});
    const pns_path* path = &it->first;
    if (!inserted || parent == nullptr)
        return path;
    pns_path_links& parent_links = paths_.at(*parent);
    it->second.next_sibling = parent_links.first_child;
    parent_links.first_child = path;
    return path;
}

const pns_path* pns_linked_path_pool::find_first_child(const pns_path* path) const {
    DEBUG_ASSERT(path != nullptr);
    return paths_.at(*path).first_child;
}

const pns_path* pns_linked_path_pool::find_next_sibling(const pns_path* path) const {
    DEBUG_ASSERT(path != nullptr);
    return paths_.at(*path).next_sibling;
}

void pns_linked_path_pool::erase_path(const pns_path* path) {
    DEBUG_ASSERT(path != nullptr);
    const auto it = paths_.find(*path);
    DEBUG_ASSERT(it != paths_.end());
    paths_.erase(it);
}

void pns_linked_path_pool::detach_children(const pns_path* path) {
    DEBUG_ASSERT(path != nullptr);
    paths_.at(*path).first_child = nullptr;
}

size_t pns_linked_path_pool::child_depth(const pns_path* parent) {
    if (parent == nullptr)
        return 1;
    return parent->depth + 1;
}
