#ifndef DBUCT_PNS_GALLIUM_REWARD_HPP
#define DBUCT_PNS_GALLIUM_REWARD_HPP

#include "value_objects/pns_path.hpp"

// Gallium's DBUCT rewards. An episode that ends in a conflict or spends its budget earns minus the depth of the path
// it ended on, unit propagations included, so a branch whose episodes run longer earns less; a solution earns 0.
template<typename IGetCurrentPath>
struct dbuct_pns_gallium_reward {
    dbuct_pns_gallium_reward(IGetCurrentPath& get_current_path);
    double conflict_reward(const pns_path* nogood) const;
    double solution_reward() const;
    double exhaustion_reward() const;

private:
    double termination_reward() const;

    IGetCurrentPath& get_current_path_;
};

#define DBUCT_PNS_GALLIUM_REWARD_TEMPLATE template<typename IGetCurrentPath>
#define DBUCT_PNS_GALLIUM_REWARD          dbuct_pns_gallium_reward<IGetCurrentPath>

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
DBUCT_PNS_GALLIUM_REWARD::dbuct_pns_gallium_reward(IGetCurrentPath& get_current_path)
    : get_current_path_(get_current_path) {}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::conflict_reward(const pns_path*) const {
    return termination_reward();
}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::solution_reward() const {
    return 0.0;
}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::exhaustion_reward() const {
    return termination_reward();
}

DBUCT_PNS_GALLIUM_REWARD_TEMPLATE
double DBUCT_PNS_GALLIUM_REWARD::termination_reward() const {
    const pns_path* termination = get_current_path_.current();
    if (termination == nullptr)
        return 0.0;
    return -static_cast<double>(termination->depth);
}

#undef DBUCT_PNS_GALLIUM_REWARD
#undef DBUCT_PNS_GALLIUM_REWARD_TEMPLATE

#endif
