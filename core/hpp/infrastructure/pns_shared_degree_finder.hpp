#ifndef PNS_SHARED_DEGREE_FINDER_HPP
#define PNS_SHARED_DEGREE_FINDER_HPP

#include <cstddef>
#include <cstdint>
#include "value_objects/lineage.hpp"
#include "debug_assert.hpp"

// Finds a goal's shared degree: for each representative it holds, how many other goals hold it too, summed. A goal
// sharing two representatives with one other goal counts that goal twice.
template<typename IFindRepresentatives, typename ICountGoalsHolding>
struct pns_shared_degree_finder {
    pns_shared_degree_finder(IFindRepresentatives& find_representatives, ICountGoalsHolding& count_goals_holding);
    size_t find_shared_degree(const goal_lineage* gl) const;

private:
    IFindRepresentatives& find_representatives_;
    ICountGoalsHolding& count_goals_holding_;
};

#define PNS_SHARED_DEGREE_FINDER_TEMPLATE template<typename IFindRepresentatives, typename ICountGoalsHolding>
#define PNS_SHARED_DEGREE_FINDER          pns_shared_degree_finder<IFindRepresentatives, ICountGoalsHolding>

PNS_SHARED_DEGREE_FINDER_TEMPLATE
PNS_SHARED_DEGREE_FINDER::pns_shared_degree_finder(IFindRepresentatives& find_representatives,
                                                   ICountGoalsHolding& count_goals_holding)
    : find_representatives_(find_representatives)
    , count_goals_holding_(count_goals_holding) {}

PNS_SHARED_DEGREE_FINDER_TEMPLATE
size_t PNS_SHARED_DEGREE_FINDER::find_shared_degree(const goal_lineage* gl) const {
    const auto* representatives = find_representatives_.find_representatives(gl);
    if (representatives == nullptr)
        return 0;
    size_t degree = 0;
    for (const uint32_t representative : *representatives) {
        const size_t holders = count_goals_holding_.count_goals_holding(representative);
        DEBUG_ASSERT(holders > 0);
        degree += holders - 1;
    }
    return degree;
}

#undef PNS_SHARED_DEGREE_FINDER
#undef PNS_SHARED_DEGREE_FINDER_TEMPLATE

#endif
