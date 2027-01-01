#ifndef PNS_UNIFICATION_READ_FINDER_HPP
#define PNS_UNIFICATION_READ_FINDER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/pns_clash.hpp"

// Finds which shared bindings a goal and a head rest on, whether or not they unify: unifies them on fresh scratch
// bindings, over the shared bindings made up to the node they were recorded at, and returns the keys of every shared
// binding that unification read.
template<typename ISetHorizon, typename IClearScratchBindings, typename IClearReads, typename IUnify,
         typename IGetReads>
struct pns_unification_read_finder {
    pns_unification_read_finder(ISetHorizon& set_horizon,
                                IClearScratchBindings& clear_scratch_bindings,
                                IClearReads& clear_reads,
                                IUnify& unify,
                                const IGetReads& get_reads);
    std::vector<uint32_t> explain(const pns_clash& clash);

private:
    ISetHorizon& set_horizon_;
    IClearScratchBindings& clear_scratch_bindings_;
    IClearReads& clear_reads_;
    IUnify& unify_;
    const IGetReads& get_reads_;
};

#define PNS_UNIFICATION_READ_FINDER_TEMPLATE \
    template<typename ISetHorizon, typename IClearScratchBindings, typename IClearReads, typename IUnify, \
             typename IGetReads>
#define PNS_UNIFICATION_READ_FINDER \
    pns_unification_read_finder<ISetHorizon, IClearScratchBindings, IClearReads, IUnify, IGetReads>

PNS_UNIFICATION_READ_FINDER_TEMPLATE
PNS_UNIFICATION_READ_FINDER::pns_unification_read_finder(ISetHorizon& set_horizon,
                                                         IClearScratchBindings& clear_scratch_bindings,
                                                         IClearReads& clear_reads,
                                                         IUnify& unify,
                                                         const IGetReads& get_reads)
    : set_horizon_(set_horizon)
    , clear_scratch_bindings_(clear_scratch_bindings)
    , clear_reads_(clear_reads)
    , unify_(unify)
    , get_reads_(get_reads) {}

PNS_UNIFICATION_READ_FINDER_TEMPLATE
std::vector<uint32_t> PNS_UNIFICATION_READ_FINDER::explain(const pns_clash& clash) {
    set_horizon_.set_horizon(clash.node);
    clear_scratch_bindings_.clear_bindings();
    clear_reads_.clear_reads();
    auto unification = unify_.unify(clash.unification.goal, clash.unification.head);
    while (!unification.done()) {
        unification.resume();
        if (!unification.has_yield())
            continue;
        unification.consume_yield();
    }
    return get_reads_.get_reads();
}

#undef PNS_UNIFICATION_READ_FINDER
#undef PNS_UNIFICATION_READ_FINDER_TEMPLATE

#endif
