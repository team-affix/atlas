#ifndef PNS_GOAL_CHOOSER_WEIGHTS_HPP
#define PNS_GOAL_CHOOSER_WEIGHTS_HPP

#include <compare>

// How often each way of choosing the goal to resolve next is picked, in proportion to the others: the oldest pending
// unit goal, the goal the guides name, the goal the heuristic picks, and any active goal at random. A way that has no
// goal to give is passed over and the rest share its part. A weight of zero leaves a way out unless no other gives a
// goal.
struct pns_goal_chooser_weights {
    double unit;
    double guided;
    double heuristic;
    double random;
    auto operator<=>(const pns_goal_chooser_weights&) const = default;
};

#endif
