#ifndef PNS_NOGOOD_FILTER_HPP
#define PNS_NOGOOD_FILTER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_nogood_child.hpp"

// Eliminates the candidates of a goal that the stream of nogood children yields: drops each one's unification head,
// deactivates it, and records the nogood that eliminated it against the goal.
template<typename IFindNogoodChildren, typename IRemoveHead, typename IDeactivateCandidate,
         typename IAddNogoodElimination>
struct pns_nogood_filter {
    pns_nogood_filter(IFindNogoodChildren& find_nogood_children,
                      IRemoveHead& remove_head,
                      IDeactivateCandidate& deactivate_candidate,
                      IAddNogoodElimination& add_nogood_elimination);
    void filter_nogoods(const goal_lineage* gl);

private:
    IFindNogoodChildren& find_nogood_children_;
    IRemoveHead& remove_head_;
    IDeactivateCandidate& deactivate_candidate_;
    IAddNogoodElimination& add_nogood_elimination_;
};

#define PNS_NOGOOD_FILTER_TEMPLATE                                                                         \
    template<typename IFindNogoodChildren, typename IRemoveHead, typename IDeactivateCandidate,            \
             typename IAddNogoodElimination>
#define PNS_NOGOOD_FILTER                                                                                  \
    pns_nogood_filter<IFindNogoodChildren, IRemoveHead, IDeactivateCandidate, IAddNogoodElimination>

PNS_NOGOOD_FILTER_TEMPLATE
PNS_NOGOOD_FILTER::pns_nogood_filter(IFindNogoodChildren& find_nogood_children,
                                     IRemoveHead& remove_head,
                                     IDeactivateCandidate& deactivate_candidate,
                                     IAddNogoodElimination& add_nogood_elimination)
    : find_nogood_children_(find_nogood_children)
    , remove_head_(remove_head)
    , deactivate_candidate_(deactivate_candidate)
    , add_nogood_elimination_(add_nogood_elimination) {}

PNS_NOGOOD_FILTER_TEMPLATE
void PNS_NOGOOD_FILTER::filter_nogoods(const goal_lineage* gl) {
    auto nogood_children = find_nogood_children_.find_nogood_children(gl);
    while (!nogood_children.done()) {
        nogood_children.resume();
        if (!nogood_children.has_yield())
            continue;
        const pns_nogood_child nogood_child = nogood_children.consume_yield();
        remove_head_.remove_head(nogood_child.resolution);
        deactivate_candidate_.deactivate(nogood_child.resolution);
        add_nogood_elimination_.add_nogood_elimination(gl, nogood_child.node);
    }
}

#undef PNS_NOGOOD_FILTER
#undef PNS_NOGOOD_FILTER_TEMPLATE

#endif
