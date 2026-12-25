#ifndef PNS_NOGOOD_LEARNER_HPP
#define PNS_NOGOOD_LEARNER_HPP

#include <optional>
#include <utility>
#include <vector>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// Learns the nogoods a conflict set implies. The newest decision in the set fails with it and is recorded as a
// nogood. If every other option of that decision has failed too, their sets and the reasons its goal had no other
// options are merged in, the decision is removed, and the next newest decision is learned the same way. Returns the
// decision to retract, or nothing when the set becomes empty: the goals are refuted.
template<typename IFindTurn, typename IInsertNogood, typename IFindFailedAlternatives, typename IFindConflictSet>
struct pns_nogood_learner {
    pns_nogood_learner(IFindTurn& find_turn,
                       IInsertNogood& insert_nogood,
                       IFindFailedAlternatives& find_failed_alternatives,
                       IFindConflictSet& find_conflict_set);
    std::optional<const pns_path*> learn(pns_conflict_set conflict_set);

private:
    IFindTurn& find_turn_;
    IInsertNogood& insert_nogood_;
    IFindFailedAlternatives& find_failed_alternatives_;
    IFindConflictSet& find_conflict_set_;
};

#define PNS_NOGOOD_LEARNER_TEMPLATE \
    template<typename IFindTurn, typename IInsertNogood, typename IFindFailedAlternatives, typename IFindConflictSet>
#define PNS_NOGOOD_LEARNER \
    pns_nogood_learner<IFindTurn, IInsertNogood, IFindFailedAlternatives, IFindConflictSet>

PNS_NOGOOD_LEARNER_TEMPLATE
PNS_NOGOOD_LEARNER::pns_nogood_learner(IFindTurn& find_turn,
                                       IInsertNogood& insert_nogood,
                                       IFindFailedAlternatives& find_failed_alternatives,
                                       IFindConflictSet& find_conflict_set)
    : find_turn_(find_turn)
    , insert_nogood_(insert_nogood)
    , find_failed_alternatives_(find_failed_alternatives)
    , find_conflict_set_(find_conflict_set) {}

PNS_NOGOOD_LEARNER_TEMPLATE
std::optional<const pns_path*> PNS_NOGOOD_LEARNER::learn(pns_conflict_set conflict_set) {
    while (!conflict_set.decisions.empty()) {
        const pns_path* newest = nullptr;
        size_t newest_turn_count = 0;
        for (const pns_path* decision : conflict_set.decisions) {
            const pns_turn_record* turn = find_turn_.find_turn(decision);
            DEBUG_ASSERT(turn != nullptr);
            if (turn->turn_count <= newest_turn_count)
                continue;
            newest = decision;
            newest_turn_count = turn->turn_count;
        }
        insert_nogood_.insert_nogood(newest, conflict_set);
        const std::optional<pns_conflict_set> alternatives = find_failed_alternatives_.find_failed_alternatives(newest);
        if (!alternatives.has_value())
            return newest;
        const pns_conflict_set goal_reasons = find_conflict_set_.find_conflict_set(newest->resolution->parent);
        std::vector<const pns_path*> merged;
        merged.reserve(conflict_set.decisions.size() + alternatives.value().decisions.size()
                       + goal_reasons.decisions.size());
        merged.insert(merged.end(), conflict_set.decisions.begin(), conflict_set.decisions.end());
        merged.insert(merged.end(), alternatives.value().decisions.begin(), alternatives.value().decisions.end());
        merged.insert(merged.end(), goal_reasons.decisions.begin(), goal_reasons.decisions.end());
        conflict_set = pns_conflict_set::of(std::move(merged));
        std::erase(conflict_set.decisions, newest);
    }
    return std::nullopt;
}

#undef PNS_NOGOOD_LEARNER
#undef PNS_NOGOOD_LEARNER_TEMPLATE

#endif
