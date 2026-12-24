#ifndef PNS_UNIFICATION_RECORDING_NODE_RECORDER_HPP
#define PNS_UNIFICATION_RECORDING_NODE_RECORDER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"

// Fills the episode's slot for recording a resolution's path node: records the goal and head the resolution unifies
// against the node, then records the node.
template<typename IFindResolutionUnification, typename IRecordUnification, typename IRecordNode>
struct pns_unification_recording_node_recorder {
    pns_unification_recording_node_recorder(IFindResolutionUnification& find_resolution_unification,
                                            IRecordUnification& record_unification,
                                            IRecordNode& record_node);
    void record_node(const resolution_lineage* rl, const pns_path* node);

private:
    IFindResolutionUnification& find_resolution_unification_;
    IRecordUnification& record_unification_;
    IRecordNode& record_node_;
};

#define PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE \
    template<typename IFindResolutionUnification, typename IRecordUnification, typename IRecordNode>
#define PNS_UNIFICATION_RECORDING_NODE_RECORDER \
    pns_unification_recording_node_recorder<IFindResolutionUnification, IRecordUnification, IRecordNode>

PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE
PNS_UNIFICATION_RECORDING_NODE_RECORDER::pns_unification_recording_node_recorder(
    IFindResolutionUnification& find_resolution_unification,
    IRecordUnification& record_unification,
    IRecordNode& record_node)
    : find_resolution_unification_(find_resolution_unification)
    , record_unification_(record_unification)
    , record_node_(record_node) {}

PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE
void PNS_UNIFICATION_RECORDING_NODE_RECORDER::record_node(const resolution_lineage* rl, const pns_path* node) {
    record_unification_.record_unification(node, find_resolution_unification_.find_resolution_unification(rl));
    record_node_.record_node(rl, node);
}

#undef PNS_UNIFICATION_RECORDING_NODE_RECORDER
#undef PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE

#endif
