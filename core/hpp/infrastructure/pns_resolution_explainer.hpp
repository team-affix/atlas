#ifndef PNS_RESOLUTION_EXPLAINER_HPP
#define PNS_RESOLUTION_EXPLAINER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"
#include "debug_assert.hpp"

// Finds which shared bindings a resolution's unification read. Unification commits its bindings already dereferenced
// through the shared ones it read, so a binding a resolution made can depend on earlier bindings. This unifies the
// resolution's goal and head again on fresh scratch bindings, over the shared bindings made before the resolution's
// path node, and returns the keys of every shared binding that unification read.
template<typename IFindUnification, typename ISetHorizon, typename IClearScratchBindings, typename IClearReads,
         typename IUnify, typename IGetReads>
struct pns_resolution_explainer {
    pns_resolution_explainer(IFindUnification& find_unification,
                             ISetHorizon& set_horizon,
                             IClearScratchBindings& clear_scratch_bindings,
                             IClearReads& clear_reads,
                             IUnify& unify,
                             IGetReads& get_reads);
    std::vector<uint32_t> explain_resolution(const pns_path* node);

private:
    IFindUnification& find_unification_;
    ISetHorizon& set_horizon_;
    IClearScratchBindings& clear_scratch_bindings_;
    IClearReads& clear_reads_;
    IUnify& unify_;
    IGetReads& get_reads_;
};

#define PNS_RESOLUTION_EXPLAINER_TEMPLATE                                                                   \
    template<typename IFindUnification, typename ISetHorizon, typename IClearScratchBindings, \
             typename IClearReads, typename IUnify, typename IGetReads>
#define PNS_RESOLUTION_EXPLAINER \
    pns_resolution_explainer<IFindUnification, ISetHorizon, IClearScratchBindings, IClearReads, IUnify, IGetReads>

PNS_RESOLUTION_EXPLAINER_TEMPLATE
PNS_RESOLUTION_EXPLAINER::pns_resolution_explainer(IFindUnification& find_unification,
                                                   ISetHorizon& set_horizon,
                                                   IClearScratchBindings& clear_scratch_bindings,
                                                   IClearReads& clear_reads,
                                                   IUnify& unify,
                                                   IGetReads& get_reads)
    : find_unification_(find_unification)
    , set_horizon_(set_horizon)
    , clear_scratch_bindings_(clear_scratch_bindings)
    , clear_reads_(clear_reads)
    , unify_(unify)
    , get_reads_(get_reads) {}

PNS_RESOLUTION_EXPLAINER_TEMPLATE
std::vector<uint32_t> PNS_RESOLUTION_EXPLAINER::explain_resolution(const pns_path* node) {
    const pns_resolution_unification& unification = find_unification_.find_unification(node);
    set_horizon_.set_horizon(node->parent);
    clear_scratch_bindings_.clear_bindings();
    clear_reads_.clear_reads();
    auto unification_run = unify_.unify(unification.goal, unification.head);
    while (!unification_run.done()) {
        unification_run.resume();
        if (!unification_run.has_yield())
            continue;
        unification_run.consume_yield();
    }
    DEBUG_ASSERT(unification_run.result());
    return get_reads_.get_reads();
}

#undef PNS_RESOLUTION_EXPLAINER
#undef PNS_RESOLUTION_EXPLAINER_TEMPLATE

#endif
