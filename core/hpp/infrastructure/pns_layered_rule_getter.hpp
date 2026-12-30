#ifndef PNS_LAYERED_RULE_GETTER_HPP
#define PNS_LAYERED_RULE_GETTER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"
#include "value_objects/pns_tabling_ids.hpp"

// Gets a rule by id: a rule made during the search from the generated rules, any other from the program.
template<typename IGetProgramRule, typename IGetGeneratedRule>
struct pns_layered_rule_getter {
    pns_layered_rule_getter(const IGetProgramRule& get_program_rule,
                            const IGetGeneratedRule& get_generated_rule);
    const rule* get_rule(rule_id id) const;

private:
    const IGetProgramRule& get_program_rule_;
    const IGetGeneratedRule& get_generated_rule_;
};

#define PNS_LAYERED_RULE_GETTER_TEMPLATE template<typename IGetProgramRule, typename IGetGeneratedRule>
#define PNS_LAYERED_RULE_GETTER pns_layered_rule_getter<IGetProgramRule, IGetGeneratedRule>

PNS_LAYERED_RULE_GETTER_TEMPLATE
PNS_LAYERED_RULE_GETTER::pns_layered_rule_getter(const IGetProgramRule& get_program_rule,
                                                 const IGetGeneratedRule& get_generated_rule)
    : get_program_rule_(get_program_rule)
    , get_generated_rule_(get_generated_rule) {}

PNS_LAYERED_RULE_GETTER_TEMPLATE
const rule* PNS_LAYERED_RULE_GETTER::get_rule(rule_id id) const {
    if (id >= k_first_generated_rule_id)
        return get_generated_rule_.get_generated_rule(id);
    return get_program_rule_.get_rule(id);
}

#undef PNS_LAYERED_RULE_GETTER
#undef PNS_LAYERED_RULE_GETTER_TEMPLATE

#endif
