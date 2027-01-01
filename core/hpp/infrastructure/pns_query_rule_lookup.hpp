#ifndef PNS_QUERY_RULE_LOOKUP_HPP
#define PNS_QUERY_RULE_LOOKUP_HPP

#include <cstdint>
#include "infrastructure/rule_id_set.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_tabling_ids.hpp"

// Looks up the rules a goal's functor may match. The root goal matches the query's task, which keeps it from being in
// conflict until its turn, when it is resolved through its table; any other functor is looked up in the program.
template<typename ILookupProgramRules>
struct pns_query_rule_lookup {
    pns_query_rule_lookup(const ILookupProgramRules& lookup_program_rules, rule_id query);
    const rule_id_set& lookup_rule_by_outermost_functor(uint32_t functor_id) const;

private:
    const ILookupProgramRules& lookup_program_rules_;
    rule_id_set query_rules_;
};

#define PNS_QUERY_RULE_LOOKUP_TEMPLATE template<typename ILookupProgramRules>
#define PNS_QUERY_RULE_LOOKUP pns_query_rule_lookup<ILookupProgramRules>

PNS_QUERY_RULE_LOOKUP_TEMPLATE
PNS_QUERY_RULE_LOOKUP::pns_query_rule_lookup(const ILookupProgramRules& lookup_program_rules, rule_id query)
    : lookup_program_rules_(lookup_program_rules)
    , query_rules_() {
    query_rules_.insert(query);
}

PNS_QUERY_RULE_LOOKUP_TEMPLATE
const rule_id_set& PNS_QUERY_RULE_LOOKUP::lookup_rule_by_outermost_functor(uint32_t functor_id) const {
    if (functor_id == k_task_functor_id)
        return query_rules_;
    return lookup_program_rules_.lookup_rule_by_outermost_functor(functor_id);
}

#undef PNS_QUERY_RULE_LOOKUP
#undef PNS_QUERY_RULE_LOOKUP_TEMPLATE

#endif
