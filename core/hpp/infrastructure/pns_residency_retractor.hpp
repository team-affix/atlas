#ifndef PNS_RESIDENCY_RETRACTOR_HPP
#define PNS_RESIDENCY_RETRACTOR_HPP

#include <cstddef>

// Fills a retractor slot: retracts, then trims resident memory and starts a new epoch, so the memory kept resident is
// checked once per episode, between episodes, and touches are told apart by episode.
template<typename IRetract, typename ITrimResidency, typename IAdvanceEpoch>
struct pns_residency_retractor {
    pns_residency_retractor(IRetract& retract, ITrimResidency& trim_residency, IAdvanceEpoch& advance_epoch);
    void retract(double reward, size_t kept_turns);

private:
    IRetract& retract_;
    ITrimResidency& trim_residency_;
    IAdvanceEpoch& advance_epoch_;
};

#define PNS_RESIDENCY_RETRACTOR_TEMPLATE template<typename IRetract, typename ITrimResidency, typename IAdvanceEpoch>
#define PNS_RESIDENCY_RETRACTOR          pns_residency_retractor<IRetract, ITrimResidency, IAdvanceEpoch>

PNS_RESIDENCY_RETRACTOR_TEMPLATE
PNS_RESIDENCY_RETRACTOR::pns_residency_retractor(IRetract& retract, ITrimResidency& trim_residency,
                                                 IAdvanceEpoch& advance_epoch)
    : retract_(retract)
    , trim_residency_(trim_residency)
    , advance_epoch_(advance_epoch) {}

PNS_RESIDENCY_RETRACTOR_TEMPLATE
void PNS_RESIDENCY_RETRACTOR::retract(double reward, size_t kept_turns) {
    retract_.retract(reward, kept_turns);
    trim_residency_.trim_residency();
    advance_epoch_.advance_epoch();
}

#undef PNS_RESIDENCY_RETRACTOR
#undef PNS_RESIDENCY_RETRACTOR_TEMPLATE

#endif
