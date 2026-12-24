#ifndef PNS_CLASH_RECORDING_ROUTER_HPP
#define PNS_CLASH_RECORDING_ROUTER_HPP

#include "value_objects/elimination_result.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_resolution_unification.hpp"
#include "debug_assert.hpp"

// Fills the episode's slot for routing eliminations that unification yields: routes the eliminated candidate, then
// records its clash, and the path node the search is at, against its goal. Unification only eliminates linked
// candidates of active goals, so every such route eliminates.
template<typename IFindResolutionUnification, typename IRoute, typename IGetCurrentPath, typename IAddClash>
struct pns_clash_recording_router {
    pns_clash_recording_router(IFindResolutionUnification& find_resolution_unification,
                               IRoute& route,
                               IGetCurrentPath& get_current_path,
                               IAddClash& add_clash);
    elimination_result route(const resolution_lineage* rl);

private:
    IFindResolutionUnification& find_resolution_unification_;
    IRoute& route_;
    IGetCurrentPath& get_current_path_;
    IAddClash& add_clash_;
};

#define PNS_CLASH_RECORDING_ROUTER_TEMPLATE \
    template<typename IFindResolutionUnification, typename IRoute, typename IGetCurrentPath, typename IAddClash>
#define PNS_CLASH_RECORDING_ROUTER \
    pns_clash_recording_router<IFindResolutionUnification, IRoute, IGetCurrentPath, IAddClash>

PNS_CLASH_RECORDING_ROUTER_TEMPLATE
PNS_CLASH_RECORDING_ROUTER::pns_clash_recording_router(IFindResolutionUnification& find_resolution_unification,
                                                       IRoute& route,
                                                       IGetCurrentPath& get_current_path,
                                                       IAddClash& add_clash)
    : find_resolution_unification_(find_resolution_unification)
    , route_(route)
    , get_current_path_(get_current_path)
    , add_clash_(add_clash) {}

PNS_CLASH_RECORDING_ROUTER_TEMPLATE
elimination_result PNS_CLASH_RECORDING_ROUTER::route(const resolution_lineage* rl) {
    const pns_resolution_unification unification = find_resolution_unification_.find_resolution_unification(rl);
    const elimination_result result = route_.route(rl);
    DEBUG_ASSERT(result == elimination_result::eliminated);
    add_clash_.add_clash(rl->parent, pns_clash{.unification = unification, .node = get_current_path_.current()});
    return result;
}

#undef PNS_CLASH_RECORDING_ROUTER
#undef PNS_CLASH_RECORDING_ROUTER_TEMPLATE

#endif
