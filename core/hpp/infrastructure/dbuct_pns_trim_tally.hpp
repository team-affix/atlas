#ifndef DBUCT_PNS_TRIM_TALLY_HPP
#define DBUCT_PNS_TRIM_TALLY_HPP

#include "value_objects/dbuct_pns_trim_totals.hpp"

// Counts, over a run, the nogoods trimmed below and the path nodes and DBUCT tree nodes erased. Trimming itself counts
// nothing: counters in its slots call this.
struct dbuct_pns_trim_tally {
    dbuct_pns_trim_tally();
    void count_nogood();
    void count_path_node();
    void count_tree_node();
    dbuct_pns_trim_totals trim_totals() const;

private:
    dbuct_pns_trim_totals totals_;
};

#endif
