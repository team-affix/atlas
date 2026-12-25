#ifndef PNS_LINEAGE_PINNING_PATH_INTERNER_HPP
#define PNS_LINEAGE_PINNING_PATH_INTERNER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Interns a path node and pins its resolution's lineage, so the lineage outlives the frame it was made in, as the node
// does.
template<typename IPinResolutionLineage, typename IInternPath>
struct pns_lineage_pinning_path_interner {
    pns_lineage_pinning_path_interner(IPinResolutionLineage& pin_resolution_lineage, IInternPath& intern_path);
    const pns_path* intern_path(const pns_path* parent, const resolution_lineage* resolution);

private:
    IPinResolutionLineage& pin_resolution_lineage_;
    IInternPath& intern_path_;
};

#define PNS_LINEAGE_PINNING_PATH_INTERNER_TEMPLATE template<typename IPinResolutionLineage, typename IInternPath>
#define PNS_LINEAGE_PINNING_PATH_INTERNER          pns_lineage_pinning_path_interner<IPinResolutionLineage, IInternPath>

PNS_LINEAGE_PINNING_PATH_INTERNER_TEMPLATE
PNS_LINEAGE_PINNING_PATH_INTERNER::pns_lineage_pinning_path_interner(IPinResolutionLineage& pin_resolution_lineage,
                                                                     IInternPath& intern_path)
    : pin_resolution_lineage_(pin_resolution_lineage)
    , intern_path_(intern_path) {}

PNS_LINEAGE_PINNING_PATH_INTERNER_TEMPLATE
const pns_path* PNS_LINEAGE_PINNING_PATH_INTERNER::intern_path(const pns_path* parent,
                                                               const resolution_lineage* resolution) {
    pin_resolution_lineage_.pin_resolution_lineage(resolution);
    return intern_path_.intern_path(parent, resolution);
}

#undef PNS_LINEAGE_PINNING_PATH_INTERNER
#undef PNS_LINEAGE_PINNING_PATH_INTERNER_TEMPLATE

#endif
