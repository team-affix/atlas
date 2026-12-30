#include "infrastructure/pns_generated_rules.hpp"
#include <utility>
#include "value_objects/pns_tabling_ids.hpp"

pns_generated_rules::pns_generated_rules()
    : rules_() {}

rule_id pns_generated_rules::push_rule(rule r) {
    rules_.push_back(std::move(r));
    return k_first_generated_rule_id + rules_.size() - 1;
}

const rule* pns_generated_rules::get_generated_rule(rule_id id) const {
    return &rules_.at(id - k_first_generated_rule_id);
}
