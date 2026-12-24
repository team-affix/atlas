#ifndef PNS_RESOLUTION_REASON_RECORDER_HPP
#define PNS_RESOLUTION_REASON_RECORDER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"

// Records the reasons conflict analysis needs about a resolution, when the resolution is made: the goal and head it
// unifies, against its path node, and its path node.
template<typename IFindResolutionUnification, typename IRecordUnification, typename IRecordNode>
struct pns_resolution_reason_recorder {
    pns_resolution_reason_recorder(IFindResolutionUnification& find_resolution_unification,
                                   IRecordUnification& record_unification,
                                   IRecordNode& record_node);
    void record_resolution(const resolution_lineage* rl, const pns_path* node);

private:
    IFindResolutionUnification& find_resolution_unification_;
    IRecordUnification& record_unification_;
    IRecordNode& record_node_;
};

#define PNS_RESOLUTION_REASON_RECORDER_TEMPLATE \
    template<typename IFindResolutionUnification, typename IRecordUnification, typename IRecordNode>
#define PNS_RESOLUTION_REASON_RECORDER \
    pns_resolution_reason_recorder<IFindResolutionUnification, IRecordUnification, IRecordNode>

PNS_RESOLUTION_REASON_RECORDER_TEMPLATE
PNS_RESOLUTION_REASON_RECORDER::pns_resolution_reason_recorder(IFindResolutionUnification& find_resolution_unification,
                                                               IRecordUnification& record_unification,
                                                               IRecordNode& record_node)
    : find_resolution_unification_(find_resolution_unification)
    , record_unification_(record_unification)
    , record_node_(record_node) {}

PNS_RESOLUTION_REASON_RECORDER_TEMPLATE
void PNS_RESOLUTION_REASON_RECORDER::record_resolution(const resolution_lineage* rl, const pns_path* node) {
    record_unification_.record_unification(node, find_resolution_unification_.find_resolution_unification(rl));
    record_node_.record_node(rl, node);
}

#undef PNS_RESOLUTION_REASON_RECORDER
#undef PNS_RESOLUTION_REASON_RECORDER_TEMPLATE

#endif
