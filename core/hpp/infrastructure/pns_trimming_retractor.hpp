#ifndef PNS_TRIMMING_RETRACTOR_HPP
#define PNS_TRIMMING_RETRACTOR_HPP

#include <cstddef>
#include <optional>
#include "value_objects/pns_path.hpp"

// Retracts the search, then trims below each nogood learned since the last retraction. After retracting, the search
// stands above every such nogood, so nothing it still holds lies below one.
template<typename IRetract, typename IPopUntrimmed, typename ITrimBelow>
struct pns_trimming_retractor {
    pns_trimming_retractor(IRetract& retract, IPopUntrimmed& pop_untrimmed, ITrimBelow& trim_below);
    void retract(double reward, size_t kept_turns);

private:
    IRetract& retract_;
    IPopUntrimmed& pop_untrimmed_;
    ITrimBelow& trim_below_;
};

#define PNS_TRIMMING_RETRACTOR_TEMPLATE template<typename IRetract, typename IPopUntrimmed, typename ITrimBelow>
#define PNS_TRIMMING_RETRACTOR          pns_trimming_retractor<IRetract, IPopUntrimmed, ITrimBelow>

PNS_TRIMMING_RETRACTOR_TEMPLATE
PNS_TRIMMING_RETRACTOR::pns_trimming_retractor(IRetract& retract, IPopUntrimmed& pop_untrimmed,
                                               ITrimBelow& trim_below)
    : retract_(retract)
    , pop_untrimmed_(pop_untrimmed)
    , trim_below_(trim_below) {}

PNS_TRIMMING_RETRACTOR_TEMPLATE
void PNS_TRIMMING_RETRACTOR::retract(double reward, size_t kept_turns) {
    retract_.retract(reward, kept_turns);
    for (std::optional<const pns_path*> nogood = pop_untrimmed_.pop_untrimmed(); nogood.has_value();
         nogood = pop_untrimmed_.pop_untrimmed())
        trim_below_.trim_below(nogood.value());
}

#undef PNS_TRIMMING_RETRACTOR
#undef PNS_TRIMMING_RETRACTOR_TEMPLATE

#endif
