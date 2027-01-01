#ifndef PNS_RANDOM_TURN_GOAL_CHOOSER_HPP
#define PNS_RANDOM_TURN_GOAL_CHOOSER_HPP

#include <cstddef>
#include <iterator>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"
#include "debug_assert.hpp"

// Chooses the goal to resolve next at random, every active goal being equally likely, and has it take its turn. A
// pending unit goal is not preferred, and may itself be the goal chosen.
template<typename IListActiveGoals, typename ISampleIndex>
struct pns_random_turn_goal_chooser {
    pns_random_turn_goal_chooser(const IListActiveGoals& list_active_goals, ISampleIndex& sample_index);
    pns_goal_choice choose_goal();

private:
    const IListActiveGoals& list_active_goals_;
    ISampleIndex& sample_index_;
};

#define PNS_RANDOM_TURN_GOAL_CHOOSER_TEMPLATE template<typename IListActiveGoals, typename ISampleIndex>
#define PNS_RANDOM_TURN_GOAL_CHOOSER          pns_random_turn_goal_chooser<IListActiveGoals, ISampleIndex>

PNS_RANDOM_TURN_GOAL_CHOOSER_TEMPLATE
PNS_RANDOM_TURN_GOAL_CHOOSER::pns_random_turn_goal_chooser(const IListActiveGoals& list_active_goals,
                                                           ISampleIndex& sample_index)
    : list_active_goals_(list_active_goals)
    , sample_index_(sample_index) {}

PNS_RANDOM_TURN_GOAL_CHOOSER_TEMPLATE
pns_goal_choice PNS_RANDOM_TURN_GOAL_CHOOSER::choose_goal() {
    const auto& goals = list_active_goals_.list_active_goals();
    DEBUG_ASSERT(!goals.empty());
    const size_t goal_index = sample_index_.sample_index(goals.size());
    return pns_goal_choice{.goal = *std::next(goals.begin(), static_cast<std::ptrdiff_t>(goal_index)), .unit = false};
}

#undef PNS_RANDOM_TURN_GOAL_CHOOSER
#undef PNS_RANDOM_TURN_GOAL_CHOOSER_TEMPLATE

#endif
