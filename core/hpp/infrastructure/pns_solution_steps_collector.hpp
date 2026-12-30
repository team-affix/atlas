#ifndef PNS_SOLUTION_STEPS_COLLECTOR_HPP
#define PNS_SOLUTION_STEPS_COLLECTOR_HPP

#include <utility>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"

// Collects the steps that block a solution from being found again: every decision on the path, and every turn left
// with one option by a nogood that rests on a table. Such a turn chose nothing, but it will have a choice again once
// that table grows, and the solution must stay blocked then.
template<typename IGetCurrentPath, typename IFindTurn, typename IGetNogoodEliminations, typename IGetTableReads>
struct pns_solution_steps_collector {
    pns_solution_steps_collector(const IGetCurrentPath& get_current_path,
                                 const IFindTurn& find_turn,
                                 const IGetNogoodEliminations& get_nogood_eliminations,
                                 const IGetTableReads& get_table_reads);
    pns_conflict_set collect_decisions() const;

private:
    bool is_forced_for_now(const goal_lineage* gl) const;

    const IGetCurrentPath& get_current_path_;
    const IFindTurn& find_turn_;
    const IGetNogoodEliminations& get_nogood_eliminations_;
    const IGetTableReads& get_table_reads_;
};

#define PNS_SOLUTION_STEPS_COLLECTOR_TEMPLATE \
    template<typename IGetCurrentPath, typename IFindTurn, typename IGetNogoodEliminations, typename IGetTableReads>
#define PNS_SOLUTION_STEPS_COLLECTOR \
    pns_solution_steps_collector<IGetCurrentPath, IFindTurn, IGetNogoodEliminations, IGetTableReads>

PNS_SOLUTION_STEPS_COLLECTOR_TEMPLATE
PNS_SOLUTION_STEPS_COLLECTOR::pns_solution_steps_collector(const IGetCurrentPath& get_current_path,
                                                           const IFindTurn& find_turn,
                                                           const IGetNogoodEliminations& get_nogood_eliminations,
                                                           const IGetTableReads& get_table_reads)
    : get_current_path_(get_current_path)
    , find_turn_(find_turn)
    , get_nogood_eliminations_(get_nogood_eliminations)
    , get_table_reads_(get_table_reads) {}

PNS_SOLUTION_STEPS_COLLECTOR_TEMPLATE
pns_conflict_set PNS_SOLUTION_STEPS_COLLECTOR::collect_decisions() const {
    std::vector<const pns_path*> steps;
    for (const pns_path* node = get_current_path_.current(); node != nullptr; node = node->parent) {
        const pns_turn_record* turn = find_turn_.find_turn(node);
        if (turn == nullptr)
            continue;
        const bool decision = turn->options.size() >= 2;
        if (decision || is_forced_for_now(node->resolution->parent))
            steps.push_back(node);
    }
    return pns_conflict_set::of(std::move(steps));
}

PNS_SOLUTION_STEPS_COLLECTOR_TEMPLATE
bool PNS_SOLUTION_STEPS_COLLECTOR::is_forced_for_now(const goal_lineage* gl) const {
    for (const pns_path* nogood : get_nogood_eliminations_.get_nogood_eliminations(gl)) {
        if (!get_table_reads_.get_table_reads(nogood).empty())
            return true;
    }
    return false;
}

#undef PNS_SOLUTION_STEPS_COLLECTOR
#undef PNS_SOLUTION_STEPS_COLLECTOR_TEMPLATE

#endif
