#ifndef PNS_ANSWER_RECORDER_HPP
#define PNS_ANSWER_RECORDER_HPP

#include <cstdint>
#include <unordered_map>
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/rule.hpp"

// Records the answer a solved table task found: its call under the current bindings, with its variables renumbered.
// An answer the table already has is dropped; a new one becomes a fact, and that fact joins the table's answers.
template<typename IFindTaskNode, typename IGetCall, typename IFindUnification, typename INormalize,
         typename IIsKnownAnswer, typename IInsertKnownAnswer, typename IPushRule, typename IInsertAnswer>
struct pns_answer_recorder {
    pns_answer_recorder(const IFindTaskNode& find_task_node,
                        const IGetCall& get_call,
                        const IFindUnification& find_unification,
                        INormalize& normalize,
                        const IIsKnownAnswer& is_known_answer,
                        IInsertKnownAnswer& insert_known_answer,
                        IPushRule& push_rule,
                        IInsertAnswer& insert_answer);
    void record_answer();

private:
    const IFindTaskNode& find_task_node_;
    const IGetCall& get_call_;
    const IFindUnification& find_unification_;
    INormalize& normalize_;
    const IIsKnownAnswer& is_known_answer_;
    IInsertKnownAnswer& insert_known_answer_;
    IPushRule& push_rule_;
    IInsertAnswer& insert_answer_;
};

#define PNS_ANSWER_RECORDER_TEMPLATE \
    template<typename IFindTaskNode, typename IGetCall, typename IFindUnification, typename INormalize, \
             typename IIsKnownAnswer, typename IInsertKnownAnswer, typename IPushRule, typename IInsertAnswer>
#define PNS_ANSWER_RECORDER \
    pns_answer_recorder<IFindTaskNode, IGetCall, IFindUnification, INormalize, IIsKnownAnswer, IInsertKnownAnswer, \
                        IPushRule, IInsertAnswer>

PNS_ANSWER_RECORDER_TEMPLATE
PNS_ANSWER_RECORDER::pns_answer_recorder(const IFindTaskNode& find_task_node,
                                         const IGetCall& get_call,
                                         const IFindUnification& find_unification,
                                         INormalize& normalize,
                                         const IIsKnownAnswer& is_known_answer,
                                         IInsertKnownAnswer& insert_known_answer,
                                         IPushRule& push_rule,
                                         IInsertAnswer& insert_answer)
    : find_task_node_(find_task_node)
    , get_call_(get_call)
    , find_unification_(find_unification)
    , normalize_(normalize)
    , is_known_answer_(is_known_answer)
    , insert_known_answer_(insert_known_answer)
    , push_rule_(push_rule)
    , insert_answer_(insert_answer) {}

PNS_ANSWER_RECORDER_TEMPLATE
void PNS_ANSWER_RECORDER::record_answer() {
    const pns_path* task_node = find_task_node_.find_task_node();
    const expr* call = get_call_.get_call(task_node->resolution->idx);
    const uint32_t frame_offset = find_unification_.find_unification(task_node).head.frame_offset;
    std::unordered_map<uint32_t, uint32_t> translation;
    const expr* answer = normalize_.normalize(framed_expr{call, frame_offset}, 0, translation);
    if (is_known_answer_.is_known_answer(call, answer))
        return;
    insert_known_answer_.insert_known_answer(call, answer);
    const rule_id fact = push_rule_.push_rule(rule{answer, {}, static_cast<uint32_t>(translation.size())});
    insert_answer_.insert_answer(call, fact);
}

#undef PNS_ANSWER_RECORDER
#undef PNS_ANSWER_RECORDER_TEMPLATE

#endif
