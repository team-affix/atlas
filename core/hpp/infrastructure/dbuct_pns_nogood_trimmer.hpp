#ifndef DBUCT_PNS_NOGOOD_TRIMMER_HPP
#define DBUCT_PNS_NOGOOD_TRIMMER_HPP

#include <cstddef>
#include "value_objects/pns_path.hpp"

// Trims everything below a nogood: the path nodes and what is kept for them, then the DBUCT tree nodes below its
// turn's tree node. Records how many of each were erased.
template<typename ITrimPathsBelow, typename ITrimTreeBelow, typename IRecordTrim>
struct dbuct_pns_nogood_trimmer {
    dbuct_pns_nogood_trimmer(ITrimPathsBelow& trim_paths_below,
                             ITrimTreeBelow& trim_tree_below,
                             IRecordTrim& record_trim);
    void trim_below(const pns_path* nogood);

private:
    ITrimPathsBelow& trim_paths_below_;
    ITrimTreeBelow& trim_tree_below_;
    IRecordTrim& record_trim_;
};

#define DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE \
    template<typename ITrimPathsBelow, typename ITrimTreeBelow, typename IRecordTrim>
#define DBUCT_PNS_NOGOOD_TRIMMER          dbuct_pns_nogood_trimmer<ITrimPathsBelow, ITrimTreeBelow, IRecordTrim>

DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE
DBUCT_PNS_NOGOOD_TRIMMER::dbuct_pns_nogood_trimmer(ITrimPathsBelow& trim_paths_below,
                                                   ITrimTreeBelow& trim_tree_below,
                                                   IRecordTrim& record_trim)
    : trim_paths_below_(trim_paths_below)
    , trim_tree_below_(trim_tree_below)
    , record_trim_(record_trim) {}

DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE
void DBUCT_PNS_NOGOOD_TRIMMER::trim_below(const pns_path* nogood) {
    const size_t path_nodes = trim_paths_below_.trim_paths_below(nogood);
    const size_t tree_nodes = trim_tree_below_.trim_tree_below(nogood);
    record_trim_.record_trim(path_nodes, tree_nodes);
}

#undef DBUCT_PNS_NOGOOD_TRIMMER
#undef DBUCT_PNS_NOGOOD_TRIMMER_TEMPLATE

#endif
