#ifndef PNS_TABLE_TASKS_HPP
#define PNS_TABLE_TASKS_HPP

#include <optional>
#include <unordered_map>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"

// Maps each table to the task that fills it, and back. The root goal's table is mapped to the query's task.
struct pns_table_tasks {
    pns_table_tasks();
    void insert_task(const expr* call, rule_id task);
    std::optional<rule_id> find_task(const expr* call) const;
    const expr* get_call(rule_id task) const;

private:
    std::unordered_map<const expr*, rule_id> tasks_;
    std::unordered_map<rule_id, const expr*> calls_;
};

#endif
