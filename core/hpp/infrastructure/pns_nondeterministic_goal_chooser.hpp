#ifndef PNS_NONDETERMINISTIC_GOAL_CHOOSER_HPP
#define PNS_NONDETERMINISTIC_GOAL_CHOOSER_HPP

#include "value_objects/pns_goal_choice.hpp"
#include "debug_assert.hpp"

// Chooses the goal to resolve next through one of two goal choosers, picked at random: the first with the probability
// given at construction, the second otherwise. Only the picked chooser is asked.
template<typename ISampleFraction, typename IChooseGoal0, typename IChooseGoal1>
struct pns_nondeterministic_goal_chooser {
    pns_nondeterministic_goal_chooser(ISampleFraction& sample_fraction, IChooseGoal0& choose_goal0,
                                      IChooseGoal1& choose_goal1, double first_probability);
    pns_goal_choice choose_goal();

private:
    ISampleFraction& sample_fraction_;
    IChooseGoal0& choose_goal0_;
    IChooseGoal1& choose_goal1_;
    double first_probability_;
};

#define PNS_NONDETERMINISTIC_GOAL_CHOOSER_TEMPLATE \
    template<typename ISampleFraction, typename IChooseGoal0, typename IChooseGoal1>
#define PNS_NONDETERMINISTIC_GOAL_CHOOSER pns_nondeterministic_goal_chooser<ISampleFraction, IChooseGoal0, IChooseGoal1>

PNS_NONDETERMINISTIC_GOAL_CHOOSER_TEMPLATE
PNS_NONDETERMINISTIC_GOAL_CHOOSER::pns_nondeterministic_goal_chooser(ISampleFraction& sample_fraction,
                                                                     IChooseGoal0& choose_goal0,
                                                                     IChooseGoal1& choose_goal1,
                                                                     double first_probability)
    : sample_fraction_(sample_fraction)
    , choose_goal0_(choose_goal0)
    , choose_goal1_(choose_goal1)
    , first_probability_(first_probability) {
    DEBUG_ASSERT(first_probability >= 0.0 && first_probability <= 1.0);
}

PNS_NONDETERMINISTIC_GOAL_CHOOSER_TEMPLATE
pns_goal_choice PNS_NONDETERMINISTIC_GOAL_CHOOSER::choose_goal() {
    const bool first_picked = sample_fraction_.sample_fraction() < first_probability_;
    if (first_picked)
        return choose_goal0_.choose_goal();
    return choose_goal1_.choose_goal();
}

#undef PNS_NONDETERMINISTIC_GOAL_CHOOSER
#undef PNS_NONDETERMINISTIC_GOAL_CHOOSER_TEMPLATE

#endif
