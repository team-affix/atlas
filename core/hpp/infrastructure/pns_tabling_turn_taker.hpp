#ifndef PNS_TABLING_TURN_TAKER_HPP
#define PNS_TABLING_TURN_TAKER_HPP

#include <optional>
#include "value_objects/lineage.hpp"

// Takes a goal's turn: through its table if it is a tabled goal, otherwise through the program's rules.
template<typename IIsTabledGoal, typename ITakeAnswerTurn, typename ITakeRuleTurn>
struct pns_tabling_turn_taker {
    pns_tabling_turn_taker(const IIsTabledGoal& is_tabled_goal,
                           ITakeAnswerTurn& take_answer_turn,
                           ITakeRuleTurn& take_rule_turn);
    std::optional<const resolution_lineage*> take_turn(const goal_lineage* gl);

private:
    const IIsTabledGoal& is_tabled_goal_;
    ITakeAnswerTurn& take_answer_turn_;
    ITakeRuleTurn& take_rule_turn_;
};

#define PNS_TABLING_TURN_TAKER_TEMPLATE \
    template<typename IIsTabledGoal, typename ITakeAnswerTurn, typename ITakeRuleTurn>
#define PNS_TABLING_TURN_TAKER pns_tabling_turn_taker<IIsTabledGoal, ITakeAnswerTurn, ITakeRuleTurn>

PNS_TABLING_TURN_TAKER_TEMPLATE
PNS_TABLING_TURN_TAKER::pns_tabling_turn_taker(const IIsTabledGoal& is_tabled_goal,
                                               ITakeAnswerTurn& take_answer_turn,
                                               ITakeRuleTurn& take_rule_turn)
    : is_tabled_goal_(is_tabled_goal)
    , take_answer_turn_(take_answer_turn)
    , take_rule_turn_(take_rule_turn) {}

PNS_TABLING_TURN_TAKER_TEMPLATE
std::optional<const resolution_lineage*> PNS_TABLING_TURN_TAKER::take_turn(const goal_lineage* gl) {
    if (is_tabled_goal_.is_tabled(gl))
        return take_answer_turn_.take_turn(gl);
    return take_rule_turn_.take_turn(gl);
}

#undef PNS_TABLING_TURN_TAKER
#undef PNS_TABLING_TURN_TAKER_TEMPLATE

#endif
