#ifndef PNS_TABLE_OPENER_HPP
#define PNS_TABLE_OPENER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"
#include "value_objects/pns_tabling_ids.hpp"

// Opens the table of a call unless it is already open. Opening makes the table's task: a rule whose body is the call
// and whose head is the root goal with variables the call does not use, so the task shares nothing with the query.
// The task joins the root goal table's answers, which makes it an option of the root goal.
template<typename IFindTask, typename ICountVars, typename IMakeVar, typename IMakeFunctor, typename IPushRule,
         typename IInsertTask, typename IInsertAnswer>
struct pns_table_opener {
    pns_table_opener(const IFindTask& find_task,
                     const ICountVars& count_vars,
                     IMakeVar& make_var,
                     IMakeFunctor& make_functor,
                     IPushRule& push_rule,
                     IInsertTask& insert_task,
                     IInsertAnswer& insert_answer,
                     uint32_t root_var_count);
    void open_table(const expr* call);

private:
    const IFindTask& find_task_;
    const ICountVars& count_vars_;
    IMakeVar& make_var_;
    IMakeFunctor& make_functor_;
    IPushRule& push_rule_;
    IInsertTask& insert_task_;
    IInsertAnswer& insert_answer_;
    uint32_t root_var_count_;
};

#define PNS_TABLE_OPENER_TEMPLATE \
    template<typename IFindTask, typename ICountVars, typename IMakeVar, typename IMakeFunctor, typename IPushRule, \
             typename IInsertTask, typename IInsertAnswer>
#define PNS_TABLE_OPENER \
    pns_table_opener<IFindTask, ICountVars, IMakeVar, IMakeFunctor, IPushRule, IInsertTask, IInsertAnswer>

PNS_TABLE_OPENER_TEMPLATE
PNS_TABLE_OPENER::pns_table_opener(const IFindTask& find_task,
                                   const ICountVars& count_vars,
                                   IMakeVar& make_var,
                                   IMakeFunctor& make_functor,
                                   IPushRule& push_rule,
                                   IInsertTask& insert_task,
                                   IInsertAnswer& insert_answer,
                                   uint32_t root_var_count)
    : find_task_(find_task)
    , count_vars_(count_vars)
    , make_var_(make_var)
    , make_functor_(make_functor)
    , push_rule_(push_rule)
    , insert_task_(insert_task)
    , insert_answer_(insert_answer)
    , root_var_count_(root_var_count) {}

PNS_TABLE_OPENER_TEMPLATE
void PNS_TABLE_OPENER::open_table(const expr* call) {
    if (find_task_.find_task(call).has_value())
        return;
    const uint32_t call_var_count = count_vars_.count_vars(call);
    std::vector<const expr*> root_vars;
    std::vector<const expr*> head_vars;
    for (uint32_t index = 0; index < root_var_count_; ++index) {
        root_vars.push_back(make_var_.make_var(index));
        head_vars.push_back(make_var_.make_var(call_var_count + index));
    }
    const expr* root_goal = make_functor_.make_functor(k_task_functor_id, root_vars);
    const expr* head = make_functor_.make_functor(k_task_functor_id, head_vars);
    const rule_id task = push_rule_.push_rule(rule{head, {call}, call_var_count + root_var_count_});
    insert_task_.insert_task(call, task);
    insert_answer_.insert_answer(root_goal, task);
}

#undef PNS_TABLE_OPENER
#undef PNS_TABLE_OPENER_TEMPLATE

#endif
