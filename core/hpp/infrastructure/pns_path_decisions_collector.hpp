#ifndef PNS_PATH_DECISIONS_COLLECTOR_HPP
#define PNS_PATH_DECISIONS_COLLECTOR_HPP

#include <utility>
#include <vector>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"

// Collects every decision on the current path, the conflict set that blocks the solution the path reached.
template<typename IGetCurrentPath, typename IFindTurn>
struct pns_path_decisions_collector {
    pns_path_decisions_collector(IGetCurrentPath& get_current_path, IFindTurn& find_turn);
    pns_conflict_set collect_decisions() const;

private:
    IGetCurrentPath& get_current_path_;
    IFindTurn& find_turn_;
};

#define PNS_PATH_DECISIONS_COLLECTOR_TEMPLATE template<typename IGetCurrentPath, typename IFindTurn>
#define PNS_PATH_DECISIONS_COLLECTOR          pns_path_decisions_collector<IGetCurrentPath, IFindTurn>

PNS_PATH_DECISIONS_COLLECTOR_TEMPLATE
PNS_PATH_DECISIONS_COLLECTOR::pns_path_decisions_collector(IGetCurrentPath& get_current_path, IFindTurn& find_turn)
    : get_current_path_(get_current_path)
    , find_turn_(find_turn) {}

PNS_PATH_DECISIONS_COLLECTOR_TEMPLATE
pns_conflict_set PNS_PATH_DECISIONS_COLLECTOR::collect_decisions() const {
    std::vector<const pns_path*> decisions;
    for (const pns_path* node = get_current_path_.current(); node != nullptr; node = node->parent) {
        const pns_turn_record* turn = find_turn_.find_turn(node);
        const bool decision = turn != nullptr && turn->options.size() >= 2;
        if (!decision)
            continue;
        decisions.push_back(node);
    }
    return pns_conflict_set::of(std::move(decisions));
}

#undef PNS_PATH_DECISIONS_COLLECTOR
#undef PNS_PATH_DECISIONS_COLLECTOR_TEMPLATE

#endif
