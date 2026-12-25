#ifndef PNS_MHU_ELIMINATION_GENERATOR_HPP
#define PNS_MHU_ELIMINATION_GENERATOR_HPP

#include <algorithm>
#include <cstdint>
#include <deque>
#include <unordered_map>
#include <variant>
#include <vector>
#include "infrastructure/coroutine.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_mhu_action.hpp"
#include "value_objects/pns_mhu_visit.hpp"
#include "value_objects/unify_head.hpp"
#include "debug_assert.hpp"

// Gallium's multi-head unification: does what dbuct_mhu_elimination_generator does, with the same slots, but keeps
// its state so that frames stop allocating. Each head unifies its goal with a candidate's head in a local bind map;
// the representatives a head's bindings reach are linked to it both ways, in small unordered lists. A representative's
// list stays once emptied, since representatives are few and reused; a resolution's list goes, since resolutions keep
// coming. Constraining a resolution drops its goal's other heads, binds the shared variables its head bound,
// and re-synchronizes every head linked to those variables, yielding each head that no longer unifies. Undo is one
// flat log of single-link changes and one flat log of local bind maps given a frame, each marked at every push.
template<typename IBindMap, typename IBindCommonVar, typename IWhnfCommonExpr,
         typename IAcquireBindMap, typename IReleaseBindMap, typename IEmplaceBindMap,
         typename IMakeBindMap, typename IUnifier, typename IUnifierFactory,
         typename IMakeResolutionLineage, typename IMakeVar, typename IGlobalize,
         typename IGetGoalCandidateRuleIds>
struct pns_mhu_elimination_generator {
    pns_mhu_elimination_generator(IBindCommonVar& bind_common_var,
                                  IWhnfCommonExpr& whnf_common_expr,
                                  IMakeResolutionLineage& make_resolution_lineage,
                                  IMakeVar& make_var,
                                  IGlobalize& globalize,
                                  IAcquireBindMap& acquire_bind_map,
                                  IReleaseBindMap& release_bind_map,
                                  IEmplaceBindMap& emplace_bind_map,
                                  IMakeBindMap& make_bind_map,
                                  IUnifierFactory& unifier_factory,
                                  const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids);

    bool try_add_head(const resolution_lineage* lineage, framed_expr goal, framed_expr head);
    coroutine<const resolution_lineage*, void> constrain(const resolution_lineage* lineage);
    void remove_head(const resolution_lineage* lineage);

    void push_frame();
    void pop_frame();

private:
    using head_t = unify_head<IBindMap, IUnifier>;
    using action_t = pns_mhu_action<IBindMap, IUnifier>;
    using visit_t = pns_mhu_visit<IBindMap>;
    using rep_list_t = std::vector<uint32_t>;
    using lineage_list_t = std::vector<const resolution_lineage*>;

    coroutine<const resolution_lineage*, void> accept_bindings(IBindMap& local_bind_map, rep_list_t reps);
    coroutine<const resolution_lineage*, void> rebase_all(uint32_t rep);
    bool sync_and_link(const resolution_lineage* lineage, IUnifier& unifier, IBindMap& local_bind_map);
    coroutine<uint32_t, bool> synchronize(IUnifier& unifier, IBindMap& local_bind_map);
    void push_touched(uint32_t bound_key, IBindMap& local_bind_map);
    void link(const rep_list_t& reps, const resolution_lineage* lineage);
    lineage_list_t unlink_rep(uint32_t rep);
    rep_list_t unlink_resolution(const resolution_lineage* lineage);
    void erase_rep_of_lineage(const resolution_lineage* lineage, uint32_t rep);

    void log(action_t action);
    void undo_action(const action_t& action);
    void visit(IBindMap* bind_map);

    IBindCommonVar& bind_common_var_;
    IWhnfCommonExpr& whnf_common_expr_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IMakeVar& make_var_;
    IGlobalize& globalize_;
    IAcquireBindMap& acquire_bind_map_;
    IReleaseBindMap& release_bind_map_;
    IEmplaceBindMap& emplace_bind_map_;
    IMakeBindMap& make_bind_map_;
    IUnifierFactory& unifier_factory_;
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;

    std::deque<head_t> heads_;
    std::unordered_map<const resolution_lineage*, head_t*> head_of_lineage_;
    std::unordered_map<uint32_t, lineage_list_t> lineages_of_rep_;
    std::unordered_map<const resolution_lineage*, rep_list_t> reps_of_lineage_;
    std::unordered_map<IBindMap*, size_t> visit_marks_;
    rep_list_t touched_vars_;
    rep_list_t synced_reps_;
    std::vector<action_t> actions_;
    std::vector<visit_t> visits_;
    std::vector<size_t> action_frame_starts_;
    std::vector<size_t> visit_frame_starts_;
};

#define PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE                                                                   \
    template<typename IBindMap, typename IBindCommonVar, typename IWhnfCommonExpr,                             \
             typename IAcquireBindMap, typename IReleaseBindMap, typename IEmplaceBindMap,                     \
             typename IMakeBindMap, typename IUnifier, typename IUnifierFactory,                               \
             typename IMakeResolutionLineage, typename IMakeVar, typename IGlobalize,                          \
             typename IGetGoalCandidateRuleIds>
#define PNS_MHU_ELIMINATION_GENERATOR                                                                            \
    pns_mhu_elimination_generator<IBindMap, IBindCommonVar, IWhnfCommonExpr, IAcquireBindMap, IReleaseBindMap,  \
                                  IEmplaceBindMap, IMakeBindMap, IUnifier, IUnifierFactory,                     \
                                  IMakeResolutionLineage, IMakeVar, IGlobalize, IGetGoalCandidateRuleIds>

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
PNS_MHU_ELIMINATION_GENERATOR::pns_mhu_elimination_generator(
    IBindCommonVar& bind_common_var,
    IWhnfCommonExpr& whnf_common_expr,
    IMakeResolutionLineage& make_resolution_lineage,
    IMakeVar& make_var,
    IGlobalize& globalize,
    IAcquireBindMap& acquire_bind_map,
    IReleaseBindMap& release_bind_map,
    IEmplaceBindMap& emplace_bind_map,
    IMakeBindMap& make_bind_map,
    IUnifierFactory& unifier_factory,
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids)
    : bind_common_var_(bind_common_var)
    , whnf_common_expr_(whnf_common_expr)
    , make_resolution_lineage_(make_resolution_lineage)
    , make_var_(make_var)
    , globalize_(globalize)
    , acquire_bind_map_(acquire_bind_map)
    , release_bind_map_(release_bind_map)
    , emplace_bind_map_(emplace_bind_map)
    , make_bind_map_(make_bind_map)
    , unifier_factory_(unifier_factory)
    , get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , heads_()
    , head_of_lineage_()
    , lineages_of_rep_()
    , reps_of_lineage_()
    , visit_marks_()
    , touched_vars_()
    , synced_reps_()
    , actions_()
    , visits_()
    , action_frame_starts_()
    , visit_frame_starts_() {}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
bool PNS_MHU_ELIMINATION_GENERATOR::try_add_head(const resolution_lineage* lineage, framed_expr goal,
                                                 framed_expr head) {
    IBindMap* bind_map = acquire_bind_map_.acquire();
    if (bind_map == nullptr)
        bind_map = emplace_bind_map_.emplace(make_bind_map_.make());
    else
        bind_map->clear_bindings();
    IUnifier unifier = unifier_factory_.make(bind_map);

    touched_vars_.clear();
    auto task = unifier.unify(goal, head);
    while (!task.done()) {
        task.resume();
        if (task.has_yield())
            push_touched(task.consume_yield(), *bind_map);
    }
    if (!task.result() || !sync_and_link(lineage, unifier, *bind_map)) {
        release_bind_map_.release(bind_map);
        return false;
    }

    heads_.emplace_back(head_t{bind_map, std::move(unifier)});
    log(mhu_arena_emplace{});
    head_t* added = &heads_.back();
    head_of_lineage_.insert({lineage, added});
    log(mhu_heads_insert<IBindMap, IUnifier>{lineage, added});
    return true;
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
coroutine<const resolution_lineage*, void> PNS_MHU_ELIMINATION_GENERATOR::constrain(const resolution_lineage* lineage) {
    const goal_lineage* gl = lineage->parent;
    auto& candidates = get_goal_candidate_rule_ids_.get(gl);
    auto candidate_task = candidates.iterate();
    while (!candidate_task.done()) {
        candidate_task.resume();
        if (!candidate_task.has_yield())
            continue;
        const rule_id candidate = candidate_task.consume_yield();
        if (candidate == lineage->idx)
            continue;
        remove_head(make_resolution_lineage_.make_resolution_lineage(gl, candidate));
    }

    head_t* head = head_of_lineage_.at(lineage);
    auto accept_task = accept_bindings(*head->local_bind_map, unlink_resolution(lineage));
    while (!accept_task.done()) {
        accept_task.resume();
        if (accept_task.has_yield())
            co_yield accept_task.consume_yield();
    }

    const auto it = head_of_lineage_.find(lineage);
    if (it == head_of_lineage_.end())
        co_return;
    head_t* constrained = it->second;
    head_of_lineage_.erase(it);
    log(mhu_heads_erase<IBindMap, IUnifier>{lineage, constrained});
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::remove_head(const resolution_lineage* lineage) {
    const auto it = head_of_lineage_.find(lineage);
    if (it == head_of_lineage_.end())
        return;
    head_t* removed = it->second;
    head_of_lineage_.erase(it);
    log(mhu_heads_erase<IBindMap, IUnifier>{lineage, removed});
    unlink_resolution(lineage);
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::push_frame() {
    action_frame_starts_.push_back(actions_.size());
    visit_frame_starts_.push_back(visits_.size());
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::pop_frame() {
    DEBUG_ASSERT(!visit_frame_starts_.empty());
    const size_t visit_start = visit_frame_starts_.back();
    while (visits_.size() > visit_start) {
        const visit_t& last = visits_.back();
        last.bind_map->pop_frame();
        visit_marks_[last.bind_map] = last.previous_mark;
        visits_.pop_back();
    }
    visit_frame_starts_.pop_back();

    DEBUG_ASSERT(!action_frame_starts_.empty());
    const size_t action_start = action_frame_starts_.back();
    while (actions_.size() > action_start) {
        undo_action(actions_.back());
        actions_.pop_back();
    }
    action_frame_starts_.pop_back();
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
coroutine<const resolution_lineage*, void> PNS_MHU_ELIMINATION_GENERATOR::accept_bindings(IBindMap& local_bind_map,
                                                                                          rep_list_t reps) {
    for (const uint32_t rep : reps) {
        visit(&local_bind_map);
        const expr* rep_expr = make_var_.make_var(rep);
        const framed_expr value = local_bind_map.whnf({rep_expr, 0});
        const bool unbound = rep_expr == value.skeleton && value.frame_offset == 0;
        if (unbound)
            continue;
        bind_common_var_.bind(rep, value);
        auto rebase_task = rebase_all(rep);
        while (!rebase_task.done()) {
            rebase_task.resume();
            if (rebase_task.has_yield())
                co_yield rebase_task.consume_yield();
        }
    }
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
coroutine<const resolution_lineage*, void> PNS_MHU_ELIMINATION_GENERATOR::rebase_all(uint32_t rep) {
    const lineage_list_t lineages = unlink_rep(rep);
    for (const resolution_lineage* lineage : lineages) {
        head_t* head = head_of_lineage_.at(lineage);
        touched_vars_.clear();
        touched_vars_.push_back(rep);
        visit(head->local_bind_map);
        if (sync_and_link(lineage, head->unifier, *head->local_bind_map))
            continue;
        remove_head(lineage);
        co_yield lineage;
    }
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
bool PNS_MHU_ELIMINATION_GENERATOR::sync_and_link(const resolution_lineage* lineage, IUnifier& unifier,
                                                  IBindMap& local_bind_map) {
    synced_reps_.clear();
    auto sync_task = synchronize(unifier, local_bind_map);
    while (!sync_task.done()) {
        sync_task.resume();
        if (!sync_task.has_yield())
            continue;
        const uint32_t rep = sync_task.consume_yield();
        const bool seen = std::find(synced_reps_.begin(), synced_reps_.end(), rep) != synced_reps_.end();
        if (!seen)
            synced_reps_.push_back(rep);
    }
    if (!sync_task.result())
        return false;
    link(synced_reps_, lineage);
    return true;
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
coroutine<uint32_t, bool> PNS_MHU_ELIMINATION_GENERATOR::synchronize(IUnifier& unifier, IBindMap& local_bind_map) {
    for (size_t next = 0; next < touched_vars_.size(); ++next) {
        const uint32_t var = touched_vars_[next];
        const expr* var_expr = make_var_.make_var(var);
        const framed_expr shared_value = whnf_common_expr_.whnf({var_expr, 0});
        const bool unbound = var_expr == shared_value.skeleton && shared_value.frame_offset == 0;
        if (unbound) {
            co_yield var;
            continue;
        }
        auto task = unifier.unify({var_expr, 0}, shared_value);
        while (!task.done()) {
            task.resume();
            if (task.has_yield())
                push_touched(task.consume_yield(), local_bind_map);
        }
        if (!task.result())
            co_return false;
    }
    co_return true;
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::push_touched(uint32_t bound_key, IBindMap& local_bind_map) {
    touched_vars_.push_back(bound_key);
    const framed_expr image = local_bind_map.whnf({make_var_.make_var(bound_key), 0});
    const expr::var* survivor = std::get_if<expr::var>(&image.skeleton->content);
    if (survivor == nullptr)
        return;
    touched_vars_.push_back(globalize_.globalize(image.frame_offset, survivor->index));
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::link(const rep_list_t& reps, const resolution_lineage* lineage) {
    if (reps.empty())
        return;
    for (const uint32_t rep : reps) {
        lineage_list_t& lineages = lineages_of_rep_[rep];
        const bool linked = std::find(lineages.begin(), lineages.end(), lineage) != lineages.end();
        if (linked)
            continue;
        lineages.push_back(lineage);
        log(mhu_rep_at_insert{rep, lineage});
    }
    rep_list_t& lineage_reps = reps_of_lineage_[lineage];
    for (const uint32_t rep : reps) {
        const bool linked = std::find(lineage_reps.begin(), lineage_reps.end(), rep) != lineage_reps.end();
        if (linked)
            continue;
        lineage_reps.push_back(rep);
        log(mhu_rl_at_insert{lineage, rep});
    }
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
typename PNS_MHU_ELIMINATION_GENERATOR::lineage_list_t PNS_MHU_ELIMINATION_GENERATOR::unlink_rep(uint32_t rep) {
    const auto it = lineages_of_rep_.find(rep);
    if (it == lineages_of_rep_.end())
        return lineage_list_t{};
    const lineage_list_t lineages = it->second;
    for (const resolution_lineage* lineage : lineages) {
        erase_rep_of_lineage(lineage, rep);
        log(mhu_rl_at_erase{lineage, rep});
    }
    for (const resolution_lineage* lineage : lineages)
        log(mhu_rep_at_erase{rep, lineage});
    it->second.clear();
    return lineages;
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
typename PNS_MHU_ELIMINATION_GENERATOR::rep_list_t PNS_MHU_ELIMINATION_GENERATOR::unlink_resolution(
    const resolution_lineage* lineage) {
    const auto it = reps_of_lineage_.find(lineage);
    if (it == reps_of_lineage_.end())
        return rep_list_t{};
    const rep_list_t reps = it->second;
    for (const uint32_t rep : reps) {
        std::erase(lineages_of_rep_.at(rep), lineage);
        log(mhu_rep_at_erase{rep, lineage});
    }
    for (const uint32_t rep : reps)
        log(mhu_rl_at_erase{lineage, rep});
    reps_of_lineage_.erase(lineage);
    return reps;
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::erase_rep_of_lineage(const resolution_lineage* lineage, uint32_t rep) {
    rep_list_t& reps = reps_of_lineage_.at(lineage);
    std::erase(reps, rep);
    if (reps.empty())
        reps_of_lineage_.erase(lineage);
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::log(action_t action) {
    actions_.push_back(action);
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::undo_action(const action_t& action) {
    if (std::holds_alternative<mhu_arena_emplace>(action)) {
        release_bind_map_.release(heads_.back().local_bind_map);
        heads_.pop_back();
        return;
    }
    if (const auto* insert = std::get_if<mhu_heads_insert<IBindMap, IUnifier>>(&action)) {
        head_of_lineage_.erase(insert->rl);
        return;
    }
    if (const auto* erase = std::get_if<mhu_heads_erase<IBindMap, IUnifier>>(&action)) {
        head_of_lineage_.insert({erase->rl, erase->head});
        return;
    }
    if (const auto* insert = std::get_if<mhu_rep_at_insert>(&action)) {
        std::erase(lineages_of_rep_.at(insert->rep), insert->rl);
        return;
    }
    if (const auto* erase = std::get_if<mhu_rep_at_erase>(&action)) {
        lineages_of_rep_[erase->rep].push_back(erase->rl);
        return;
    }
    if (const auto* insert = std::get_if<mhu_rl_at_insert>(&action)) {
        erase_rep_of_lineage(insert->rl, insert->rep);
        return;
    }
    const auto& erase = std::get<mhu_rl_at_erase>(action);
    reps_of_lineage_[erase.rl].push_back(erase.rep);
}

PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE
void PNS_MHU_ELIMINATION_GENERATOR::visit(IBindMap* bind_map) {
    const size_t mark = action_frame_starts_.size() + 1;
    size_t& held_mark = visit_marks_[bind_map];
    if (held_mark == mark)
        return;
    visits_.push_back(visit_t{bind_map, held_mark});
    held_mark = mark;
    bind_map->push_frame();
}

#undef PNS_MHU_ELIMINATION_GENERATOR
#undef PNS_MHU_ELIMINATION_GENERATOR_TEMPLATE

#endif
