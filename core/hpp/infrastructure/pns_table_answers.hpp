#ifndef PNS_TABLE_ANSWERS_HPP
#define PNS_TABLE_ANSWERS_HPP

#include <unordered_map>
#include <vector>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"

// Holds, per table, the rules that are its answers, in the order they were found. The table of the root goal holds the
// search's tasks. A table never loses an answer.
struct pns_table_answers {
    pns_table_answers();
    void insert_answer(const expr* call, rule_id answer);
    const std::vector<rule_id>& get_answers(const expr* call) const;

private:
    using list_t = std::vector<rule_id>;
    using map_t = std::unordered_map<const expr*, list_t>;

    map_t answers_;
    list_t none_;
};

#endif
