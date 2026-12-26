#ifndef DBUCT_PNS_PATH_ERASE_COUNTER_HPP
#define DBUCT_PNS_PATH_ERASE_COUNTER_HPP

#include "value_objects/pns_path.hpp"

// Erases a path node, then counts it. Fills the path trimmer's erase-path slot, called once per erased path node.
template<typename IErasePath, typename ICountPathNode>
struct dbuct_pns_path_erase_counter {
    dbuct_pns_path_erase_counter(IErasePath& erase_path, ICountPathNode& count_path_node);
    void erase_path(const pns_path* path);

private:
    IErasePath& erase_path_;
    ICountPathNode& count_path_node_;
};

#define DBUCT_PNS_PATH_ERASE_COUNTER_TEMPLATE template<typename IErasePath, typename ICountPathNode>
#define DBUCT_PNS_PATH_ERASE_COUNTER          dbuct_pns_path_erase_counter<IErasePath, ICountPathNode>

DBUCT_PNS_PATH_ERASE_COUNTER_TEMPLATE
DBUCT_PNS_PATH_ERASE_COUNTER::dbuct_pns_path_erase_counter(IErasePath& erase_path, ICountPathNode& count_path_node)
    : erase_path_(erase_path)
    , count_path_node_(count_path_node) {}

DBUCT_PNS_PATH_ERASE_COUNTER_TEMPLATE
void DBUCT_PNS_PATH_ERASE_COUNTER::erase_path(const pns_path* path) {
    erase_path_.erase_path(path);
    count_path_node_.count_path_node();
}

#undef DBUCT_PNS_PATH_ERASE_COUNTER
#undef DBUCT_PNS_PATH_ERASE_COUNTER_TEMPLATE

#endif
