#ifndef PNS_CLASH_EXPLAINER_HPP
#define PNS_CLASH_EXPLAINER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/pns_clash.hpp"
#include "debug_assert.hpp"

// Finds which shared bindings a clash rests on: unifies the clash's goal and head again on fresh scratch bindings
// over the shared ones, and returns the keys of every shared binding that unification read. Within an episode the
// shared bindings only grow, so the unification fails again.
template<typename IClearScratchBindings, typename IClearReads, typename IUnify, typename IGetReads>
struct pns_clash_explainer {
    pns_clash_explainer(IClearScratchBindings& clear_scratch_bindings,
                        IClearReads& clear_reads,
                        IUnify& unify,
                        IGetReads& get_reads);
    std::vector<uint32_t> explain(const pns_clash& clash);

private:
    IClearScratchBindings& clear_scratch_bindings_;
    IClearReads& clear_reads_;
    IUnify& unify_;
    IGetReads& get_reads_;
};

#define PNS_CLASH_EXPLAINER_TEMPLATE \
    template<typename IClearScratchBindings, typename IClearReads, typename IUnify, typename IGetReads>
#define PNS_CLASH_EXPLAINER pns_clash_explainer<IClearScratchBindings, IClearReads, IUnify, IGetReads>

PNS_CLASH_EXPLAINER_TEMPLATE
PNS_CLASH_EXPLAINER::pns_clash_explainer(IClearScratchBindings& clear_scratch_bindings,
                                         IClearReads& clear_reads,
                                         IUnify& unify,
                                         IGetReads& get_reads)
    : clear_scratch_bindings_(clear_scratch_bindings)
    , clear_reads_(clear_reads)
    , unify_(unify)
    , get_reads_(get_reads) {}

PNS_CLASH_EXPLAINER_TEMPLATE
std::vector<uint32_t> PNS_CLASH_EXPLAINER::explain(const pns_clash& clash) {
    clear_scratch_bindings_.clear_bindings();
    clear_reads_.clear_reads();
    auto unification = unify_.unify(clash.goal, clash.head);
    while (!unification.done()) {
        unification.resume();
        if (!unification.has_yield())
            continue;
        unification.consume_yield();
    }
    DEBUG_ASSERT(!unification.result());
    return get_reads_.get_reads();
}

#undef PNS_CLASH_EXPLAINER
#undef PNS_CLASH_EXPLAINER_TEMPLATE

#endif
