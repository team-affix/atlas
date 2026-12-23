#ifndef DBUCT_PNS_RULE_CHOOSER_HPP
#define DBUCT_PNS_RULE_CHOOSER_HPP

#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/mcts_choice.hpp"
#include "debug_assert.hpp"

// Asks DBUCT to choose one of a turn's options by its rule. A prefix-nogood solver fixes the goal of every turn, so
// the rule alone names the option.
template<typename IChoose>
struct dbuct_pns_rule_chooser {
    dbuct_pns_rule_chooser(IChoose& choose);
    const resolution_lineage* choose_option(const std::vector<const resolution_lineage*>& options);

private:
    IChoose& choose_;
};

#define DBUCT_PNS_RULE_CHOOSER_TEMPLATE template<typename IChoose>
#define DBUCT_PNS_RULE_CHOOSER          dbuct_pns_rule_chooser<IChoose>

DBUCT_PNS_RULE_CHOOSER_TEMPLATE
DBUCT_PNS_RULE_CHOOSER::dbuct_pns_rule_chooser(IChoose& choose)
    : choose_(choose) {}

DBUCT_PNS_RULE_CHOOSER_TEMPLATE
const resolution_lineage* DBUCT_PNS_RULE_CHOOSER::choose_option(const std::vector<const resolution_lineage*>& options) {
    std::vector<mcts_choice> choices;
    choices.reserve(options.size());
    for (const resolution_lineage* option : options)
        choices.push_back(option->idx);
    const rule_id chosen = std::get<rule_id>(choose_.choose(choices, choices));
    for (const resolution_lineage* option : options) {
        if (option->idx != chosen)
            continue;
        return option;
    }
    DEBUG_ASSERT(false);
    return nullptr;
}

#undef DBUCT_PNS_RULE_CHOOSER
#undef DBUCT_PNS_RULE_CHOOSER_TEMPLATE

#endif
