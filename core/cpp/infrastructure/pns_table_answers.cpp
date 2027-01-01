#include "infrastructure/pns_table_answers.hpp"

pns_table_answers::pns_table_answers()
    : answers_()
    , none_() {}

void pns_table_answers::insert_answer(const expr* call, rule_id answer) {
    answers_[call].push_back(answer);
}

const std::vector<rule_id>& pns_table_answers::get_answers(const expr* call) const {
    const auto it = answers_.find(call);
    if (it == answers_.end())
        return none_;
    return it->second;
}
