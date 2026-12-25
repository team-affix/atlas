#ifndef PNS_FAILED_ALTERNATIVES_FINDER_HPP
#define PNS_FAILED_ALTERNATIVES_FINDER_HPP

#include <optional>
#include <utility>
#include <vector>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// For a decision, finds whether every other option it had is a nogood. If so, returns the union of their conflict
// sets, less each option's own node; if any option is still open, returns nothing.
template<typename IFindTurn, typename IFindPath, typename IFindNogood>
struct pns_failed_alternatives_finder {
    pns_failed_alternatives_finder(IFindTurn& find_turn, IFindPath& find_path, IFindNogood& find_nogood);
    std::optional<pns_conflict_set> find_failed_alternatives(const pns_path* decision);

private:
    IFindTurn& find_turn_;
    IFindPath& find_path_;
    IFindNogood& find_nogood_;
};

#define PNS_FAILED_ALTERNATIVES_FINDER_TEMPLATE template<typename IFindTurn, typename IFindPath, typename IFindNogood>
#define PNS_FAILED_ALTERNATIVES_FINDER          pns_failed_alternatives_finder<IFindTurn, IFindPath, IFindNogood>

PNS_FAILED_ALTERNATIVES_FINDER_TEMPLATE
PNS_FAILED_ALTERNATIVES_FINDER::pns_failed_alternatives_finder(IFindTurn& find_turn,
                                                               IFindPath& find_path,
                                                               IFindNogood& find_nogood)
    : find_turn_(find_turn)
    , find_path_(find_path)
    , find_nogood_(find_nogood) {}

PNS_FAILED_ALTERNATIVES_FINDER_TEMPLATE
std::optional<pns_conflict_set> PNS_FAILED_ALTERNATIVES_FINDER::find_failed_alternatives(const pns_path* decision) {
    const pns_turn_record* turn = find_turn_.find_turn(decision);
    DEBUG_ASSERT(turn != nullptr);
    std::vector<const pns_path*> merged;
    for (const resolution_lineage* option : turn->options) {
        if (option == decision->resolution)
            continue;
        const pns_path* alternative = find_path_.find_path(decision->parent, option);
        if (alternative == nullptr)
            return std::nullopt;
        const pns_conflict_set* failed = find_nogood_.find_nogood(alternative);
        if (failed == nullptr)
            return std::nullopt;
        for (const pns_path* blamed : failed->decisions) {
            if (blamed == alternative)
                continue;
            merged.push_back(blamed);
        }
    }
    return pns_conflict_set::of(std::move(merged));
}

#undef PNS_FAILED_ALTERNATIVES_FINDER
#undef PNS_FAILED_ALTERNATIVES_FINDER_TEMPLATE

#endif
