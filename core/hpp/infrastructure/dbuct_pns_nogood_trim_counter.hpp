#ifndef DBUCT_PNS_NOGOOD_TRIM_COUNTER_HPP
#define DBUCT_PNS_NOGOOD_TRIM_COUNTER_HPP

#include "value_objects/pns_path.hpp"

// Trims below a nogood, then counts the nogood. Fills a trim-below slot, so trimming itself counts nothing.
template<typename ITrimBelow, typename ICountNogood>
struct dbuct_pns_nogood_trim_counter {
    dbuct_pns_nogood_trim_counter(ITrimBelow& trim_below, ICountNogood& count_nogood);
    void trim_below(const pns_path* nogood);

private:
    ITrimBelow& trim_below_;
    ICountNogood& count_nogood_;
};

#define DBUCT_PNS_NOGOOD_TRIM_COUNTER_TEMPLATE template<typename ITrimBelow, typename ICountNogood>
#define DBUCT_PNS_NOGOOD_TRIM_COUNTER          dbuct_pns_nogood_trim_counter<ITrimBelow, ICountNogood>

DBUCT_PNS_NOGOOD_TRIM_COUNTER_TEMPLATE
DBUCT_PNS_NOGOOD_TRIM_COUNTER::dbuct_pns_nogood_trim_counter(ITrimBelow& trim_below, ICountNogood& count_nogood)
    : trim_below_(trim_below)
    , count_nogood_(count_nogood) {}

DBUCT_PNS_NOGOOD_TRIM_COUNTER_TEMPLATE
void DBUCT_PNS_NOGOOD_TRIM_COUNTER::trim_below(const pns_path* nogood) {
    trim_below_.trim_below(nogood);
    count_nogood_.count_nogood();
}

#undef DBUCT_PNS_NOGOOD_TRIM_COUNTER
#undef DBUCT_PNS_NOGOOD_TRIM_COUNTER_TEMPLATE

#endif
