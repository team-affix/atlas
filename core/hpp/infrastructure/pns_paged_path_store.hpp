#ifndef PNS_PAGED_PATH_STORE_HPP
#define PNS_PAGED_PATH_STORE_HPP

#include <new>
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_paged_path_record.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Keeps path nodes, with the goal chosen at each and the tree node each turn reached, in one record per node
// (pns_paged_path_record) from injected record storage. It does what pns_linked_path_pool,
// pns_erasable_goal_choice_cache and dbuct_pns_turn_tree_nodes do together, with no hash table: a node is found by
// scanning its parent's children, and the root's children and goal choice live in a record of the root's own. Each
// record read or written is touched, so the storage can tell which records are in use. Erasing a node clears its
// links, choice and tree node before releasing its record, so a node erased twice, or read after it is erased, has
// no children, no choice and no tree node until its record is handed out again.
template<typename IAllocateRecord, typename IReleaseRecord, typename ITouch>
struct pns_paged_path_store {
    pns_paged_path_store(IAllocateRecord& allocate_record, IReleaseRecord& release_record, ITouch& touch);
    const pns_path* find_path(const pns_path* parent, const resolution_lineage* resolution) const;
    const pns_path* intern_path(const pns_path* parent, const resolution_lineage* resolution);
    const pns_path* find_first_child(const pns_path* path) const;
    const pns_path* find_next_sibling(const pns_path* path) const;
    void erase_path(const pns_path* path);
    void detach_children(const pns_path* path);
    void store_goal_choice(const pns_path* path, pns_goal_choice choice);
    const pns_goal_choice* find_goal_choice(const pns_path* path) const;
    void erase_goal_choice(const pns_path* path);
    void record_tree_node(const pns_path* turn, mcts_tree_node_id tree_node);
    const mcts_tree_node_id* find_tree_node(const pns_path* turn) const;
    void erase_tree_node(const pns_path* turn);

private:
    pns_paged_path_record* touch_record(const pns_path* path) const;

    IAllocateRecord& allocate_record_;
    IReleaseRecord& release_record_;
    ITouch& touch_;
    pns_paged_path_record* root_;
};

#define PNS_PAGED_PATH_STORE_TEMPLATE template<typename IAllocateRecord, typename IReleaseRecord, typename ITouch>
#define PNS_PAGED_PATH_STORE          pns_paged_path_store<IAllocateRecord, IReleaseRecord, ITouch>

PNS_PAGED_PATH_STORE_TEMPLATE
PNS_PAGED_PATH_STORE::pns_paged_path_store(IAllocateRecord& allocate_record, IReleaseRecord& release_record,
                                           ITouch& touch)
    : allocate_record_(allocate_record)
    , release_record_(release_record)
    , touch_(touch)
    , root_(new (allocate_record.allocate_record()) pns_paged_path_record{
          .path = pns_path{.parent = nullptr, .resolution = nullptr, .depth = 0},
          .first_child = nullptr,
          .next_sibling = nullptr,
          .choice = pns_goal_choice{.goal = nullptr, .unit = false},
          .tree_node = pns_paged_path_record::k_no_tree_node}) {}

PNS_PAGED_PATH_STORE_TEMPLATE
const pns_path* PNS_PAGED_PATH_STORE::find_path(const pns_path* parent, const resolution_lineage* resolution) const {
    const pns_path* child = touch_record(parent)->first_child;
    while (child != nullptr) {
        const pns_paged_path_record* record = touch_record(child);
        if (record->path.resolution == resolution)
            return child;
        child = record->next_sibling;
    }
    return nullptr;
}

PNS_PAGED_PATH_STORE_TEMPLATE
const pns_path* PNS_PAGED_PATH_STORE::intern_path(const pns_path* parent, const resolution_lineage* resolution) {
    const pns_path* found = find_path(parent, resolution);
    if (found != nullptr)
        return found;
    pns_paged_path_record* parent_record = touch_record(parent);
    pns_paged_path_record* record = new (allocate_record_.allocate_record()) pns_paged_path_record{
        .path = pns_path{.parent = parent, .resolution = resolution, .depth = parent_record->path.depth + 1},
        .first_child = nullptr,
        .next_sibling = parent_record->first_child,
        .choice = pns_goal_choice{.goal = nullptr, .unit = false},
        .tree_node = pns_paged_path_record::k_no_tree_node};
    touch_.touch(record);
    parent_record->first_child = &record->path;
    return &record->path;
}

PNS_PAGED_PATH_STORE_TEMPLATE
const pns_path* PNS_PAGED_PATH_STORE::find_first_child(const pns_path* path) const {
    return touch_record(path)->first_child;
}

PNS_PAGED_PATH_STORE_TEMPLATE
const pns_path* PNS_PAGED_PATH_STORE::find_next_sibling(const pns_path* path) const {
    DEBUG_ASSERT(path != nullptr);
    return touch_record(path)->next_sibling;
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::erase_path(const pns_path* path) {
    DEBUG_ASSERT(path != nullptr);
    pns_paged_path_record* record = touch_record(path);
    record->first_child = nullptr;
    record->next_sibling = nullptr;
    record->choice = pns_goal_choice{.goal = nullptr, .unit = false};
    record->tree_node = pns_paged_path_record::k_no_tree_node;
    release_record_.release_record(record);
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::detach_children(const pns_path* path) {
    touch_record(path)->first_child = nullptr;
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::store_goal_choice(const pns_path* path, pns_goal_choice choice) {
    DEBUG_ASSERT(choice.goal != nullptr);
    pns_paged_path_record* record = touch_record(path);
    DEBUG_ASSERT(record->choice.goal == nullptr);
    record->choice = choice;
}

PNS_PAGED_PATH_STORE_TEMPLATE
const pns_goal_choice* PNS_PAGED_PATH_STORE::find_goal_choice(const pns_path* path) const {
    const pns_paged_path_record* record = touch_record(path);
    if (record->choice.goal == nullptr)
        return nullptr;
    return &record->choice;
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::erase_goal_choice(const pns_path* path) {
    touch_record(path)->choice = pns_goal_choice{.goal = nullptr, .unit = false};
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::record_tree_node(const pns_path* turn, mcts_tree_node_id tree_node) {
    DEBUG_ASSERT(turn != nullptr);
    DEBUG_ASSERT(tree_node != pns_paged_path_record::k_no_tree_node);
    pns_paged_path_record* record = touch_record(turn);
    DEBUG_ASSERT(record->tree_node == pns_paged_path_record::k_no_tree_node || record->tree_node == tree_node);
    record->tree_node = tree_node;
}

PNS_PAGED_PATH_STORE_TEMPLATE
const mcts_tree_node_id* PNS_PAGED_PATH_STORE::find_tree_node(const pns_path* turn) const {
    const pns_paged_path_record* record = touch_record(turn);
    if (record->tree_node == pns_paged_path_record::k_no_tree_node)
        return nullptr;
    return &record->tree_node;
}

PNS_PAGED_PATH_STORE_TEMPLATE
void PNS_PAGED_PATH_STORE::erase_tree_node(const pns_path* turn) {
    touch_record(turn)->tree_node = pns_paged_path_record::k_no_tree_node;
}

PNS_PAGED_PATH_STORE_TEMPLATE
pns_paged_path_record* PNS_PAGED_PATH_STORE::touch_record(const pns_path* path) const {
    pns_paged_path_record* record =
        path == nullptr ? root_ : reinterpret_cast<pns_paged_path_record*>(const_cast<pns_path*>(path));
    touch_.touch(record);
    return record;
}

#undef PNS_PAGED_PATH_STORE
#undef PNS_PAGED_PATH_STORE_TEMPLATE

#endif
