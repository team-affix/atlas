#ifndef PNS_PATH_RESOLUTIONS_COLLECTOR_HPP
#define PNS_PATH_RESOLUTIONS_COLLECTOR_HPP

#include <unordered_set>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Collects the resolution of every node on the current path.
template<typename IGetCurrentPath>
struct pns_path_resolutions_collector {
    pns_path_resolutions_collector(IGetCurrentPath& get_current_path);
    std::unordered_set<const resolution_lineage*> collect_resolutions() const;

private:
    IGetCurrentPath& get_current_path_;
};

#define PNS_PATH_RESOLUTIONS_COLLECTOR_TEMPLATE template<typename IGetCurrentPath>
#define PNS_PATH_RESOLUTIONS_COLLECTOR          pns_path_resolutions_collector<IGetCurrentPath>

PNS_PATH_RESOLUTIONS_COLLECTOR_TEMPLATE
PNS_PATH_RESOLUTIONS_COLLECTOR::pns_path_resolutions_collector(IGetCurrentPath& get_current_path)
    : get_current_path_(get_current_path) {}

PNS_PATH_RESOLUTIONS_COLLECTOR_TEMPLATE
std::unordered_set<const resolution_lineage*> PNS_PATH_RESOLUTIONS_COLLECTOR::collect_resolutions() const {
    std::unordered_set<const resolution_lineage*> resolutions;
    for (const pns_path* node = get_current_path_.current(); node != nullptr; node = node->parent)
        resolutions.insert(node->resolution);
    return resolutions;
}

#undef PNS_PATH_RESOLUTIONS_COLLECTOR
#undef PNS_PATH_RESOLUTIONS_COLLECTOR_TEMPLATE

#endif
