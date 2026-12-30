#ifndef PNS_GENERATED_RULES_HPP
#define PNS_GENERATED_RULES_HPP

#include <deque>
#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"

// Holds the rules made during a search, numbered from k_first_generated_rule_id. A rule's address never changes.
struct pns_generated_rules {
    pns_generated_rules();
    rule_id push_rule(rule r);
    const rule* get_generated_rule(rule_id id) const;

private:
    std::deque<rule> rules_;
};

#endif
