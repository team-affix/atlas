#ifndef PNS_QUERY_SOLUTION_DETECTOR_HPP
#define PNS_QUERY_SOLUTION_DETECTOR_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Detects whether the current path is in the query's task, so that solving it solves the query.
template<typename IFindTaskNode>
struct pns_query_solution_detector {
    pns_query_solution_detector(const IFindTaskNode& find_task_node, rule_id query);
    bool is_query_solution() const;

private:
    const IFindTaskNode& find_task_node_;
    rule_id query_;
};

#define PNS_QUERY_SOLUTION_DETECTOR_TEMPLATE template<typename IFindTaskNode>
#define PNS_QUERY_SOLUTION_DETECTOR pns_query_solution_detector<IFindTaskNode>

PNS_QUERY_SOLUTION_DETECTOR_TEMPLATE
PNS_QUERY_SOLUTION_DETECTOR::pns_query_solution_detector(const IFindTaskNode& find_task_node, rule_id query)
    : find_task_node_(find_task_node)
    , query_(query) {}

PNS_QUERY_SOLUTION_DETECTOR_TEMPLATE
bool PNS_QUERY_SOLUTION_DETECTOR::is_query_solution() const {
    return find_task_node_.find_task_node()->resolution->idx == query_;
}

#undef PNS_QUERY_SOLUTION_DETECTOR
#undef PNS_QUERY_SOLUTION_DETECTOR_TEMPLATE

#endif
