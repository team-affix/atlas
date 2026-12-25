#ifndef DBUCT_PNS_NOGOOD_TRIMMER_HPP
#define DBUCT_PNS_NOGOOD_TRIMMER_HPP

#include "value_objects/pns_path.hpp"

// Trims everything below a nogood: the path nodes and what is kept for them, then the DBUCT tree nodes below its
// turn's tree node.
template<typename ITrimPathsBelow, typename ITrimTreeBelow>
struct dbuct_pns_nogood_trimmer {
    dbuct_pns_nogood_trimmer(ITrimPathsBelow& trim_paths_below, ITrimTreeBelow& trim_tree_below);
    void trim_below(const pns_path* nogood);

private:
    ITrimPathsBelow& trim_paths_below_;
    ITrimTreeBelow& trim_tree_below_;
};

#define DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE template<typename ITrimPathsBelow, typename ITrimTreeBelow>
#define DBUCT_PNS_NOGOOD_TRIMMER          dbuct_pns_nogood_trimmer<ITrimPathsBelow, ITrimTreeBelow>

DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE
DBUCT_PNS_NOGOOD_TRIMMER::dbuct_pns_nogood_trimmer(ITrimPathsBelow& trim_paths_below, ITrimTreeBelow& trim_tree_below)
    : trim_paths_below_(trim_paths_below)
    , trim_tree_below_(trim_tree_below) {}

DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE
void DBUCT_PNS_NOGOOD_TRIMMER::trim_below(const pns_path* nogood) {
    trim_paths_below_.trim_paths_below(nogood);
    trim_tree_below_.trim_tree_below(nogood);
}

#undef DBUCT_PNS_NOGOOD_TRIMMER
#undef DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE

#endif
