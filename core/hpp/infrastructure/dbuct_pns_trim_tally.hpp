#ifndef DBUCT_PNS_TRIM_TALLY_HPP
#define DBUCT_PNS_TRIM_TALLY_HPP

#include <cstddef>
#include "value_objects/dbuct_pns_trim_totals.hpp"

// Adds up, over a run, each trim below a nogood and the path nodes and DBUCT tree nodes it erased.
struct dbuct_pns_trim_tally {
    dbuct_pns_trim_tally();
    void record_trim(size_t path_nodes, size_t tree_nodes);
    dbuct_pns_trim_totals trim_totals() const;

private:
    dbuct_pns_trim_totals totals_;
};

#endif
