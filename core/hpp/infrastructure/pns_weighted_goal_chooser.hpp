#ifndef PNS_WEIGHTED_GOAL_CHOOSER_HPP
#define PNS_WEIGHTED_GOAL_CHOOSER_HPP

#include <array>
#include <cstddef>
#include <optional>
#include "value_objects/pns_goal_choice.hpp"
#include "debug_assert.hpp"

// Chooses the goal to resolve next from what four goal choosers choose. All four are asked first. Then one of those
// that chose a goal is picked at random, in proportion to the weights given at construction, and its goal is the one
// chosen. A chooser of weight zero is never picked that way: its goal is taken, the first such in the order of the
// choosers, only if no chooser with a weight chose a goal. One of the four must choose a goal.
template<typename ISampleFraction, typename IChooseGoal0, typename IChooseGoal1, typename IChooseGoal2,
         typename IChooseGoal3>
struct pns_weighted_goal_chooser {
    static constexpr size_t k_chooser_count = 4;

    pns_weighted_goal_chooser(ISampleFraction& sample_fraction, IChooseGoal0& choose_goal0,
                              IChooseGoal1& choose_goal1, IChooseGoal2& choose_goal2,
                              IChooseGoal3& choose_goal3, std::array<double, k_chooser_count> weights);
    pns_goal_choice choose_goal();

private:
    ISampleFraction& sample_fraction_;
    IChooseGoal0& choose_goal0_;
    IChooseGoal1& choose_goal1_;
    IChooseGoal2& choose_goal2_;
    IChooseGoal3& choose_goal3_;
    std::array<double, k_chooser_count> weights_;
};

#define PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE                                                                    \
    template<typename ISampleFraction, typename IChooseGoal0, typename IChooseGoal1,                   \
             typename IChooseGoal2, typename IChooseGoal3>
#define PNS_WEIGHTED_GOAL_CHOOSER \
    pns_weighted_goal_chooser<ISampleFraction, IChooseGoal0, IChooseGoal1, IChooseGoal2, IChooseGoal3>

PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE
PNS_WEIGHTED_GOAL_CHOOSER::pns_weighted_goal_chooser(ISampleFraction& sample_fraction,
                                                     IChooseGoal0& choose_goal0,
                                                     IChooseGoal1& choose_goal1,
                                                     IChooseGoal2& choose_goal2,
                                                     IChooseGoal3& choose_goal3,
                                                     std::array<double, k_chooser_count> weights)
    : sample_fraction_(sample_fraction)
    , choose_goal0_(choose_goal0)
    , choose_goal1_(choose_goal1)
    , choose_goal2_(choose_goal2)
    , choose_goal3_(choose_goal3)
    , weights_(weights) {
    for (const double weight : weights_)
        DEBUG_ASSERT(weight >= 0.0);
}

PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE
pns_goal_choice PNS_WEIGHTED_GOAL_CHOOSER::choose_goal() {
    const std::array<std::optional<pns_goal_choice>, k_chooser_count> choices{
        choose_goal0_.choose_goal(), choose_goal1_.choose_goal(), choose_goal2_.choose_goal(),
        choose_goal3_.choose_goal()};
    double weight_sum = 0.0;
    for (size_t chooser_index = 0; chooser_index < k_chooser_count; ++chooser_index) {
        if (choices[chooser_index].has_value())
            weight_sum += weights_[chooser_index];
    }
    const bool any_weighted = weight_sum > 0.0;
    double point = any_weighted ? sample_fraction_.sample_fraction() * weight_sum : 0.0;
    std::optional<pns_goal_choice> chosen;
    for (size_t chooser_index = 0; chooser_index < k_chooser_count; ++chooser_index) {
        const bool pickable = choices[chooser_index].has_value() && (weights_[chooser_index] > 0.0 || !any_weighted);
        if (!pickable)
            continue;
        chosen = choices[chooser_index];
        if (!any_weighted || point < weights_[chooser_index])
            break;
        point -= weights_[chooser_index];
    }
    DEBUG_ASSERT(chosen.has_value());
    return chosen.value();
}

#undef PNS_WEIGHTED_GOAL_CHOOSER
#undef PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE

#endif
