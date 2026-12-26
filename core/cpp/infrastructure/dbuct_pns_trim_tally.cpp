#include "infrastructure/dbuct_pns_trim_tally.hpp"

dbuct_pns_trim_tally::dbuct_pns_trim_tally()
    : totals_{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0} {}

void dbuct_pns_trim_tally::count_nogood() {
    ++totals_.nogoods;
}

void dbuct_pns_trim_tally::count_path_node() {
    ++totals_.path_nodes;
}

void dbuct_pns_trim_tally::count_tree_node() {
    ++totals_.tree_nodes;
}

dbuct_pns_trim_totals dbuct_pns_trim_tally::trim_totals() const {
    return totals_;
}
