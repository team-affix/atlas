#ifndef PNS_TABLE_GROWTH_REWARD_HPP
#define PNS_TABLE_GROWTH_REWARD_HPP

#include <cstddef>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Rewards a solved episode. The query's solutions earn what the solver gives a solution. A table's earn minus the
// number of answers the table holds, so a table that never stops growing loses priority to the query and to smaller
// tables.
template<typename IIsQuerySolution, typename IGetSolutionReward, typename IFindTaskNode, typename IGetCall,
         typename IGetAnswers>
struct pns_table_growth_reward {
    pns_table_growth_reward(const IIsQuerySolution& is_query_solution,
                            const IGetSolutionReward& get_solution_reward,
                            const IFindTaskNode& find_task_node,
                            const IGetCall& get_call,
                            const IGetAnswers& get_answers);
    double solution_reward() const;

private:
    const IIsQuerySolution& is_query_solution_;
    const IGetSolutionReward& get_solution_reward_;
    const IFindTaskNode& find_task_node_;
    const IGetCall& get_call_;
    const IGetAnswers& get_answers_;
};

#define PNS_TABLE_GROWTH_REWARD_TEMPLATE \
    template<typename IIsQuerySolution, typename IGetSolutionReward, typename IFindTaskNode, typename IGetCall, \
             typename IGetAnswers>
#define PNS_TABLE_GROWTH_REWARD \
    pns_table_growth_reward<IIsQuerySolution, IGetSolutionReward, IFindTaskNode, IGetCall, IGetAnswers>

PNS_TABLE_GROWTH_REWARD_TEMPLATE
PNS_TABLE_GROWTH_REWARD::pns_table_growth_reward(const IIsQuerySolution& is_query_solution,
                                                 const IGetSolutionReward& get_solution_reward,
                                                 const IFindTaskNode& find_task_node,
                                                 const IGetCall& get_call,
                                                 const IGetAnswers& get_answers)
    : is_query_solution_(is_query_solution)
    , get_solution_reward_(get_solution_reward)
    , find_task_node_(find_task_node)
    , get_call_(get_call)
    , get_answers_(get_answers) {}

PNS_TABLE_GROWTH_REWARD_TEMPLATE
double PNS_TABLE_GROWTH_REWARD::solution_reward() const {
    if (is_query_solution_.is_query_solution())
        return get_solution_reward_.solution_reward();
    const expr* call = get_call_.get_call(find_task_node_.find_task_node()->resolution->idx);
    return -static_cast<double>(get_answers_.get_answers(call).size());
}

#undef PNS_TABLE_GROWTH_REWARD
#undef PNS_TABLE_GROWTH_REWARD_TEMPLATE

#endif
