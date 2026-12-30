#ifndef PNS_QUERY_COMPLETION_DETECTOR_HPP
#define PNS_QUERY_COMPLETION_DETECTOR_HPP

#include <unordered_set>
#include <vector>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

// Detects whether the query has no more solutions. Its task must have failed, and so must the task of every table
// that failure was read from, and of every table those failures were read from, and so on. Such a set of tables is
// complete: a new answer to one of them would need a new answer from another first. Tables outside the set do not
// matter.
template<typename IFindTask, typename IFindResolutionLineage, typename IFindPath, typename IFindNogood,
         typename IGetTableReads, typename IGetRootGoalExpr>
struct pns_query_completion_detector {
    pns_query_completion_detector(const IFindTask& find_task,
                                  const IFindResolutionLineage& find_resolution_lineage,
                                  const IFindPath& find_path,
                                  const IFindNogood& find_nogood,
                                  const IGetTableReads& get_table_reads,
                                  const IGetRootGoalExpr& get_root_goal_expr);
    bool is_complete(const goal_lineage* root_goal) const;

private:
    const IFindTask& find_task_;
    const IFindResolutionLineage& find_resolution_lineage_;
    const IFindPath& find_path_;
    const IFindNogood& find_nogood_;
    const IGetTableReads& get_table_reads_;
    const IGetRootGoalExpr& get_root_goal_expr_;
};

#define PNS_QUERY_COMPLETION_DETECTOR_TEMPLATE \
    template<typename IFindTask, typename IFindResolutionLineage, typename IFindPath, typename IFindNogood, \
             typename IGetTableReads, typename IGetRootGoalExpr>
#define PNS_QUERY_COMPLETION_DETECTOR \
    pns_query_completion_detector<IFindTask, IFindResolutionLineage, IFindPath, IFindNogood, IGetTableReads, \
                                  IGetRootGoalExpr>

PNS_QUERY_COMPLETION_DETECTOR_TEMPLATE
PNS_QUERY_COMPLETION_DETECTOR::pns_query_completion_detector(
    const IFindTask& find_task,
    const IFindResolutionLineage& find_resolution_lineage,
    const IFindPath& find_path,
    const IFindNogood& find_nogood,
    const IGetTableReads& get_table_reads,
    const IGetRootGoalExpr& get_root_goal_expr)
    : find_task_(find_task)
    , find_resolution_lineage_(find_resolution_lineage)
    , find_path_(find_path)
    , find_nogood_(find_nogood)
    , get_table_reads_(get_table_reads)
    , get_root_goal_expr_(get_root_goal_expr) {}

PNS_QUERY_COMPLETION_DETECTOR_TEMPLATE
bool PNS_QUERY_COMPLETION_DETECTOR::is_complete(const goal_lineage* root_goal) const {
    std::unordered_set<const expr*> visited;
    std::vector<const expr*> pending{get_root_goal_expr_.get(root_goal->idx)};
    while (!pending.empty()) {
        const expr* call = pending.back();
        pending.pop_back();
        if (!visited.insert(call).second)
            continue;
        const resolution_lineage* task =
            find_resolution_lineage_.find_resolution_lineage(root_goal, find_task_.find_task(call).value());
        if (task == nullptr)
            return false;
        const pns_path* node = find_path_.find_path(nullptr, task);
        if (node == nullptr || find_nogood_.find_nogood(node) == nullptr)
            return false;
        for (const pns_table_read& read : get_table_reads_.get_table_reads(node))
            pending.push_back(read.call);
    }
    return true;
}

#undef PNS_QUERY_COMPLETION_DETECTOR
#undef PNS_QUERY_COMPLETION_DETECTOR_TEMPLATE

#endif
