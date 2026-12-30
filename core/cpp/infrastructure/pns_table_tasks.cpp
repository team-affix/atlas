#include "infrastructure/pns_table_tasks.hpp"
#include "debug_assert.hpp"

pns_table_tasks::pns_table_tasks()
    : tasks_()
    , calls_() {}

void pns_table_tasks::insert_task(const expr* call, rule_id task) {
    const bool inserted = tasks_.insert({call, task}).second;
    DEBUG_ASSERT(inserted);
    calls_.insert({task, call});
}

std::optional<rule_id> pns_table_tasks::find_task(const expr* call) const {
    const auto it = tasks_.find(call);
    if (it == tasks_.end())
        return std::nullopt;
    return it->second;
}

const expr* pns_table_tasks::get_call(rule_id task) const {
    return calls_.at(task);
}
