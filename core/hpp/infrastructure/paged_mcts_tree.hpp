#ifndef PAGED_MCTS_TREE_HPP
#define PAGED_MCTS_TREE_HPP

#include <new>
#include <utility>
#include <vector>
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/paged_mcts_tree_record.hpp"
#include "debug_assert.hpp"

// Keeps an MCTS tree, with each node's visits and value, in one record per node (paged_mcts_tree_record) from injected
// record storage. It does what trimmable_tree_walker, erasable_visits_table and erasable_value_table do together, with
// no hash table: a node's id is its record's address, and a child is found by scanning its parent's children. A child
// gets a new node, with no visits and value 0, the first time it is walked to. Erasing a node's children unlinks them
// and leaves their records unused, so a child walked to again gets a new id, as with trimmable_tree_walker. Each
// record read or written is touched, so the storage can tell which records are in use.
template<typename IAllocateRecord, typename ITouch>
struct paged_mcts_tree {
    paged_mcts_tree(IAllocateRecord& allocate_record, ITouch& touch);
    mcts_tree_node_id get_root_node() const;
    mcts_tree_node_id walk(mcts_tree_node_id node, const mcts_choice& choice);
    std::vector<std::pair<mcts_choice, mcts_tree_node_id>> list_children(mcts_tree_node_id node) const;
    void erase_children(mcts_tree_node_id node);
    size_t get_visits(const mcts_tree_node_id& node) const;
    void set_visits(const mcts_tree_node_id& node, size_t visits);
    void erase_visits(mcts_tree_node_id node);
    double get_value(const mcts_tree_node_id& node) const;
    void set_value(const mcts_tree_node_id& node, double value);
    void erase_value(mcts_tree_node_id node);

private:
    paged_mcts_tree_record* make_record(mcts_tree_node_id next_sibling, const mcts_choice& choice);
    paged_mcts_tree_record* touch_record(mcts_tree_node_id node) const;

    IAllocateRecord& allocate_record_;
    ITouch& touch_;
    mcts_tree_node_id root_;
};

#define PAGED_MCTS_TREE_TEMPLATE template<typename IAllocateRecord, typename ITouch>
#define PAGED_MCTS_TREE          paged_mcts_tree<IAllocateRecord, ITouch>

PAGED_MCTS_TREE_TEMPLATE
PAGED_MCTS_TREE::paged_mcts_tree(IAllocateRecord& allocate_record, ITouch& touch)
    : allocate_record_(allocate_record)
    , touch_(touch)
    , root_(reinterpret_cast<mcts_tree_node_id>(make_record(0, mcts_choice{}))) {}

PAGED_MCTS_TREE_TEMPLATE
mcts_tree_node_id PAGED_MCTS_TREE::get_root_node() const {
    return root_;
}

PAGED_MCTS_TREE_TEMPLATE
mcts_tree_node_id PAGED_MCTS_TREE::walk(mcts_tree_node_id node, const mcts_choice& choice) {
    paged_mcts_tree_record* parent = touch_record(node);
    mcts_tree_node_id child = parent->first_child;
    while (child != 0) {
        const paged_mcts_tree_record* record = touch_record(child);
        if (record->choice == choice)
            return child;
        child = record->next_sibling;
    }
    const mcts_tree_node_id made = reinterpret_cast<mcts_tree_node_id>(make_record(parent->first_child, choice));
    parent->first_child = made;
    return made;
}

PAGED_MCTS_TREE_TEMPLATE
std::vector<std::pair<mcts_choice, mcts_tree_node_id>> PAGED_MCTS_TREE::list_children(mcts_tree_node_id node) const {
    std::vector<std::pair<mcts_choice, mcts_tree_node_id>> children;
    mcts_tree_node_id child = touch_record(node)->first_child;
    while (child != 0) {
        const paged_mcts_tree_record* record = touch_record(child);
        children.emplace_back(record->choice, child);
        child = record->next_sibling;
    }
    return children;
}

PAGED_MCTS_TREE_TEMPLATE
void PAGED_MCTS_TREE::erase_children(mcts_tree_node_id node) {
    touch_record(node)->first_child = 0;
}

PAGED_MCTS_TREE_TEMPLATE
size_t PAGED_MCTS_TREE::get_visits(const mcts_tree_node_id& node) const {
    return touch_record(node)->visits;
}

PAGED_MCTS_TREE_TEMPLATE
void PAGED_MCTS_TREE::set_visits(const mcts_tree_node_id& node, size_t visits) {
    touch_record(node)->visits = visits;
}

PAGED_MCTS_TREE_TEMPLATE
void PAGED_MCTS_TREE::erase_visits(mcts_tree_node_id node) {
    touch_record(node)->visits = 0;
}

PAGED_MCTS_TREE_TEMPLATE
double PAGED_MCTS_TREE::get_value(const mcts_tree_node_id& node) const {
    return touch_record(node)->value;
}

PAGED_MCTS_TREE_TEMPLATE
void PAGED_MCTS_TREE::set_value(const mcts_tree_node_id& node, double value) {
    touch_record(node)->value = value;
}

PAGED_MCTS_TREE_TEMPLATE
void PAGED_MCTS_TREE::erase_value(mcts_tree_node_id node) {
    touch_record(node)->value = 0;
}

PAGED_MCTS_TREE_TEMPLATE
paged_mcts_tree_record* PAGED_MCTS_TREE::make_record(mcts_tree_node_id next_sibling, const mcts_choice& choice) {
    paged_mcts_tree_record* record = new (allocate_record_.allocate_record()) paged_mcts_tree_record{
        .visits = 0,
        .value = 0,
        .first_child = 0,
        .next_sibling = next_sibling,
        .choice = choice};
    touch_.touch(record);
    return record;
}

PAGED_MCTS_TREE_TEMPLATE
paged_mcts_tree_record* PAGED_MCTS_TREE::touch_record(mcts_tree_node_id node) const {
    DEBUG_ASSERT(node != 0);
    paged_mcts_tree_record* record = reinterpret_cast<paged_mcts_tree_record*>(node);
    touch_.touch(record);
    return record;
}

#undef PAGED_MCTS_TREE
#undef PAGED_MCTS_TREE_TEMPLATE

#endif
