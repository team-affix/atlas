#ifndef PNS_WEIGHTED_GOAL_CHOOSER_HPP
#define PNS_WEIGHTED_GOAL_CHOOSER_HPP

#include <array>
#include <cstddef>
#include <optional>
#include "value_objects/pns_goal_choice.hpp"
#include "debug_assert.hpp"

// Chooses the goal to resolve next through one of four goal choosers, picked at random in proportion to the weights
// given at construction. A chooser that chooses nothing is set aside and another is picked from the rest, in
// proportion to their weights, until one chooses a goal. A chooser of weight zero is never picked; it is asked, in
// the order of the choosers, only if every chooser with a weight chose nothing. One of the four must choose a goal.
template<typename ISampleFraction, typename IChooseGoal0, typename IChooseGoal1, typename IChooseGoal2,
         typename IChooseGoal3>
struct pns_weighted_goal_chooser {
    static constexpr size_t k_chooser_count = 4;

    pns_weighted_goal_chooser(ISampleFraction& sample_fraction, IChooseGoal0& choose_goal0,
                              IChooseGoal1& choose_goal1, IChooseGoal2& choose_goal2,
                              IChooseGoal3& choose_goal3, std::array<double, k_chooser_count> weights);
    pns_goal_choice choose_goal();

private:
    using asked_t = std::array<bool, k_chooser_count>;

    std::optional<size_t> pick_chooser(const asked_t& asked);
    std::optional<pns_goal_choice> ask_chooser(size_t chooser_index);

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
    asked_t asked{false, false, false, false};
    while (true) {
        const std::optional<size_t> picked = pick_chooser(asked);
        if (!picked.has_value())
            break;
        const std::optional<pns_goal_choice> choice = ask_chooser(picked.value());
        if (choice.has_value())
            return choice.value();
        asked[picked.value()] = true;
    }
    for (size_t chooser_index = 0; chooser_index < k_chooser_count; ++chooser_index) {
        if (asked[chooser_index])
            continue;
        const std::optional<pns_goal_choice> choice = ask_chooser(chooser_index);
        if (choice.has_value())
            return choice.value();
    }
    DEBUG_ASSERT(false);
    return pns_goal_choice{.goal = nullptr, .unit = false};
}

// Picks one of the choosers not yet asked, in proportion to their weights; none if no weight is left among them.
PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE
std::optional<size_t> PNS_WEIGHTED_GOAL_CHOOSER::pick_chooser(const asked_t& asked) {
    double weight_left = 0.0;
    for (size_t chooser_index = 0; chooser_index < k_chooser_count; ++chooser_index) {
        if (!asked[chooser_index])
            weight_left += weights_[chooser_index];
    }
    if (weight_left <= 0.0)
        return std::nullopt;
    double point = sample_fraction_.sample_fraction() * weight_left;
    std::optional<size_t> picked;
    for (size_t chooser_index = 0; chooser_index < k_chooser_count; ++chooser_index) {
        const bool weighted = !asked[chooser_index] && weights_[chooser_index] > 0.0;
        if (!weighted)
            continue;
        picked = chooser_index;
        if (point < weights_[chooser_index])
            break;
        point -= weights_[chooser_index];
    }
    return picked;
}

PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_WEIGHTED_GOAL_CHOOSER::ask_chooser(size_t chooser_index) {
    switch (chooser_index) {
        case 0: return choose_goal0_.choose_goal();
        case 1: return choose_goal1_.choose_goal();
        case 2: return choose_goal2_.choose_goal();
        default: return choose_goal3_.choose_goal();
    }
}

#undef PNS_WEIGHTED_GOAL_CHOOSER
#undef PNS_WEIGHTED_GOAL_CHOOSER_TEMPLATE

#endif
