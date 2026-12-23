#ifndef PNS_CLASH_RECORDING_HEAD_ADDER_HPP
#define PNS_CLASH_RECORDING_HEAD_ADDER_HPP

#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"

// Fills the candidate activator's head-adding slot: when a candidate's head cannot be added, records the clash
// against its goal.
template<typename ITryAddHead, typename IAddClash>
struct pns_clash_recording_head_adder {
    pns_clash_recording_head_adder(ITryAddHead& try_add_head, IAddClash& add_clash);
    bool try_add_head(const resolution_lineage* rl, framed_expr goal, framed_expr head);

private:
    ITryAddHead& try_add_head_;
    IAddClash& add_clash_;
};

#define PNS_CLASH_RECORDING_HEAD_ADDER_TEMPLATE template<typename ITryAddHead, typename IAddClash>
#define PNS_CLASH_RECORDING_HEAD_ADDER          pns_clash_recording_head_adder<ITryAddHead, IAddClash>

PNS_CLASH_RECORDING_HEAD_ADDER_TEMPLATE
PNS_CLASH_RECORDING_HEAD_ADDER::pns_clash_recording_head_adder(ITryAddHead& try_add_head, IAddClash& add_clash)
    : try_add_head_(try_add_head)
    , add_clash_(add_clash) {}

PNS_CLASH_RECORDING_HEAD_ADDER_TEMPLATE
bool PNS_CLASH_RECORDING_HEAD_ADDER::try_add_head(const resolution_lineage* rl, framed_expr goal, framed_expr head) {
    if (try_add_head_.try_add_head(rl, goal, head))
        return true;
    add_clash_.add_clash(rl->parent, pns_clash{.goal = goal, .head = head});
    return false;
}

#undef PNS_CLASH_RECORDING_HEAD_ADDER
#undef PNS_CLASH_RECORDING_HEAD_ADDER_TEMPLATE

#endif
