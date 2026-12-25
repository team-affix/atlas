#include "infrastructure/dbuct_pns_trim_tally.hpp"

dbuct_pns_trim_tally::dbuct_pns_trim_tally()
    : totals_{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0} {}

void dbuct_pns_trim_tally::record_trim(size_t path_nodes, size_t tree_nodes) {
    ++totals_.nogoods;
    totals_.path_nodes += path_nodes;
    totals_.tree_nodes += tree_nodes;
}

dbuct_pns_trim_totals dbuct_pns_trim_tally::trim_totals() const {
    return totals_;
}
