#ifndef DBUCT_PNS_GALLIUM_REWARD_HPP
#define DBUCT_PNS_GALLIUM_REWARD_HPP

#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// Gallium's DBUCT rewards. A conflict earns minus the decisions on the path to the nogood it taught, so a shorter
// nogood earns more; a solution earns 0; an episode that spent its budget earns minus the decisions on its path.
template<typename IFindTurn, typename IGetDecisionCount>
struct dbuct_pns_gallium_reward {
    dbuct_pns_gallium_reward(IFindTurn& find_turn, IGetDecisionCount& get_decision_count);
    double conflict_reward(const pns_path* nogood) const;
    double solution_reward() const;
    double exhaustion_reward() const;

private:
    IFindTurn& find_turn_;
    IGetDecisionCount& get_decision_count_;
};

#define DBUCT_PNS_GALLIUM_REWARD_TEMPLATE template<typename IFindTurn, typename IGetDecisionCount>
#define DBUCT_PNS_GALLIUM_REWARD          dbuct_pns_gallium_reward<IFindTurn, IGetDecisionCount>

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
DBUCT_PNS_GALLIUM_REWARD::dbuct_pns_gallium_reward(IFindTurn& find_turn, IGetDecisionCount& get_decision_count)
    : find_turn_(find_turn)
    , get_decision_count_(get_decision_count) {}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::conflict_reward(const pns_path* nogood) const {
    const pns_turn_record* turn = find_turn_.find_turn(nogood);
    DEBUG_ASSERT(turn != nullptr);
    return -static_cast<double>(turn->decision_count);
}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::solution_reward() const {
    return 0.0;
}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::exhaustion_reward() const {
    return -static_cast<double>(get_decision_count_.count());
}

#undef DBUCT_PNS_GALLIUM_REWARD
#undef DBUCT_PNS_GALLIUM_REWARD_TEMPLATE

#endif
