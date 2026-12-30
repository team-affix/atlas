#ifndef PNS_CURRENT_TASK_FINDER_HPP
#define PNS_CURRENT_TASK_FINDER_HPP

#include "value_objects/pns_path.hpp"

// Finds the path node where the current path picked its task: its first step.
template<typename IGetCurrentPath>
struct pns_current_task_finder {
    pns_current_task_finder(const IGetCurrentPath& get_current_path);
    const pns_path* find_task_node() const;

private:
    const IGetCurrentPath& get_current_path_;
};

#define PNS_CURRENT_TASK_FINDER_TEMPLATE template<typename IGetCurrentPath>
#define PNS_CURRENT_TASK_FINDER pns_current_task_finder<IGetCurrentPath>

PNS_CURRENT_TASK_FINDER_TEMPLATE
PNS_CURRENT_TASK_FINDER::pns_current_task_finder(const IGetCurrentPath& get_current_path)
    : get_current_path_(get_current_path) {}

PNS_CURRENT_TASK_FINDER_TEMPLATE
const pns_path* PNS_CURRENT_TASK_FINDER::find_task_node() const {
    const pns_path* node = get_current_path_.current();
    while (node->parent != nullptr)
        node = node->parent;
    return node;
}

#undef PNS_CURRENT_TASK_FINDER
#undef PNS_CURRENT_TASK_FINDER_TEMPLATE

#endif
