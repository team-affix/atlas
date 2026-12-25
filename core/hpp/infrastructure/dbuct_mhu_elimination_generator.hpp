#ifndef DBUCT_MHU_ELIMINATION_GENERATOR_HPP
#define DBUCT_MHU_ELIMINATION_GENERATOR_HPP

#include <algorithm>
#include <cstdint>
#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "infrastructure/coroutine.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/mhu_action.hpp"
#include "value_objects/unify_head.hpp"
#include "debug_assert.hpp"

template<typename IBindMap, typename IBindCommonVar, typename IWhnfCommonExpr,
         typename IAcquireBindMap, typename IReleaseBindMap, typename IEmplaceBindMap,
         typename IMakeBindMap, typename IUnifier, typename IUnifierFactory,
         typename IMakeResolutionLineage, typename IMakeVar, typename IGlobalize,
         typename IGetGoalCandidateRuleIds>
struct dbuct_mhu_elimination_generator {
    dbuct_mhu_elimination_generator(IBindCommonVar&, IWhnfCommonExpr&, IMakeResolutionLineage&, IMakeVar&,
                                    IGlobalize&,
                                    IAcquireBindMap&, IReleaseBindMap&, IEmplaceBindMap&, IMakeBindMap&,
                                    IUnifierFactory&, const IGetGoalCandidateRuleIds&);

    bool try_add_head(const resolution_lineage*, framed_expr goal, framed_expr head);
    coroutine<const resolution_lineage*, void> constrain(const resolution_lineage*);
    void remove_head(const resolution_lineage*);

    void push_frame();
    void pop_frame();

private:
    using head_t  = unify_head<IBindMap, IUnifier>;
    using vec_t   = std::deque<head_t>;
    using map_t   = std::unordered_map<const resolution_lineage*, head_t*>;
    using rep_map_t = std::unordered_map<uint32_t, std::vector<const resolution_lineage*>>;
    using rl_map_t  = std::unordered_map<const resolution_lineage*, std::vector<uint32_t>>;
    using action_t  = mhu_action<IBindMap, IUnifier>;

    // Where a frame's actions and visited bind maps start in the flat logs.
    struct frame {
        size_t actions_begin;
        size_t visited_begin;
    };

    coroutine<const resolution_lineage*, void> accept_bindings(IBindMap&, const std::vector<uint32_t>&);
    coroutine<const resolution_lineage*, void> rebase_all(uint32_t);
    bool sync_and_link(const resolution_lineage*, IUnifier&, IBindMap&, std::vector<uint32_t>&);
    coroutine<uint32_t, bool> synchronize(IUnifier&, IBindMap&, std::vector<uint32_t>&);
    void link(const std::vector<uint32_t>&, const resolution_lineage*);
    std::vector<const resolution_lineage*> unlink_rep(uint32_t);
    std::vector<uint32_t> unlink_resolution(const resolution_lineage*);

    void log(action_t action);
    void undo_action(const action_t& action);
    void visit(IBindMap* m);

    IBindCommonVar& bind_common_var_;
    IWhnfCommonExpr& whnf_common_expr_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IMakeVar& make_var_;
    IGlobalize& globalizer_;
    IAcquireBindMap& acquire_bind_map_;
    IReleaseBindMap& release_bind_map_;
    IEmplaceBindMap& emplace_bind_map_;
    IMakeBindMap& make_bind_map_;
    IUnifierFactory& unifier_factory_;
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;

    vec_t vec_;
    map_t map_;
    rep_map_t rep_map_;
    rl_map_t rl_map_;
    std::stack<frame, std::vector<frame>> frame_stack_;
    std::vector<action_t> actions_;
    std::vector<IBindMap*> visited_;
    std::unordered_map<IBindMap*, size_t> visit_marks_;
    std::vector<uint32_t> touched_vars_;
    std::vector<uint32_t> c_reps_;
};

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::dbuct_mhu_elimination_generator(
    IBCV& bcv, IWCE& wce, IMRL& mrl, IMV& mv, IG& g, IABM& abm, IRBM& rbm, IEBM& ebm, IMBM& mbm,
    IUF& uf, const IGCRI& gcri)
    : bind_common_var_(bcv), whnf_common_expr_(wce), make_resolution_lineage_(mrl), make_var_(mv),
      globalizer_(g),
      acquire_bind_map_(abm), release_bind_map_(rbm), emplace_bind_map_(ebm), make_bind_map_(mbm),
      unifier_factory_(uf), get_goal_candidate_rule_ids_(gcri),
      frame_stack_(std::vector<frame>{frame{0, 0}}), actions_(), visited_(), visit_marks_(), touched_vars_(),
      c_reps_() {}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
bool dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::try_add_head(
    const resolution_lineage* lineage, framed_expr lhs, framed_expr rhs) {
    IBM* bm = acquire_bind_map_.acquire();
    if (!bm)
        bm = emplace_bind_map_.emplace(make_bind_map_.make());
    else
        bm->clear_bindings();
    IU u = unifier_factory_.make(bm);

    touched_vars_.clear();
    auto task = u.unify(lhs, rhs);
    while (!task.done()) {
        task.resume();
        if (task.has_yield()) {
            const uint32_t bound_key = task.consume_yield();
            touched_vars_.push_back(bound_key);
            auto bound_expr = make_var_.make_var(bound_key);
            framed_expr image = bm->whnf({bound_expr, 0});
            const expr::var* survivor = std::get_if<expr::var>(&image.skeleton->content);
            if (survivor)
                touched_vars_.push_back(globalizer_.globalize(image.frame_offset, survivor->index));
        }
    }
    if (!task.result()) {
        release_bind_map_.release(bm);
        return false;
    }

    if (!sync_and_link(lineage, u, *bm, touched_vars_)) {
        release_bind_map_.release(bm);
        return false;
    }

    vec_.emplace_back(head_t{bm, std::move(u)});
    log(mhu_arena_emplace{});
    head_t* head_ptr = &vec_.back();
    map_.insert({lineage, head_ptr});
    log(mhu_heads_insert<IBM, IU>{lineage, head_ptr});
    return true;
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
coroutine<const resolution_lineage*, void>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::constrain(
    const resolution_lineage* lineage) {
    auto gl = lineage->parent;
    auto& candidates = get_goal_candidate_rule_ids_.get(gl);
    auto it_sm = candidates.iterate();
    while (!it_sm.done()) {
        it_sm.resume();
        if (!it_sm.has_yield())
            continue;
        const rule_id candidate = it_sm.consume_yield();
        if (candidate == lineage->idx)
            continue;
        remove_head(make_resolution_lineage_.make_resolution_lineage(gl, candidate));
    }

    head_t* head = map_.at(lineage);
    auto c_reps = unlink_resolution(lineage);
    auto sm0 = accept_bindings(*head->local_bind_map, c_reps);
    while (!sm0.done()) {
        sm0.resume();
        if (sm0.has_yield())
            co_yield sm0.consume_yield();
    }

    if (map_.contains(lineage)) {
        head_t* captured = map_.at(lineage);
        map_.erase(lineage);
        log(mhu_heads_erase<IBM, IU>{lineage, captured});
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
coroutine<const resolution_lineage*, void>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::accept_bindings(
    IBM& local_bind_map, const std::vector<uint32_t>& c_reps) {
    for (auto c_rep : c_reps) {
        visit(&local_bind_map);
        auto rep_expr = make_var_.make_var(c_rep);
        framed_expr whnf = local_bind_map.whnf({rep_expr, 0});

        if (rep_expr == whnf.skeleton && whnf.frame_offset == 0)
            continue;

        bind_common_var_.bind(c_rep, whnf);

        auto sm0 = rebase_all(c_rep);
        while (!sm0.done()) {
            sm0.resume();
            if (sm0.has_yield())
                co_yield sm0.consume_yield();
        }
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
coroutine<const resolution_lineage*, void>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::rebase_all(uint32_t rep) {
    auto remaining_rls = unlink_rep(rep);
    for (auto rl : remaining_rls) {
        touched_vars_.clear();
        touched_vars_.push_back(rep);
        visit(map_.at(rl)->local_bind_map);
        if (!sync_and_link(rl, map_.at(rl)->unifier, *map_.at(rl)->local_bind_map, touched_vars_)) {
            remove_head(rl);
            co_yield rl;
        }
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
bool dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::sync_and_link(
    const resolution_lineage* lineage, IU& unifier, IBM& local_bind_map, std::vector<uint32_t>& touched_vars) {
    c_reps_.clear();
    auto sync_task = synchronize(unifier, local_bind_map, touched_vars);
    while (!sync_task.done()) {
        sync_task.resume();
        if (!sync_task.has_yield())
            continue;
        const uint32_t c_rep = sync_task.consume_yield();
        if (std::find(c_reps_.begin(), c_reps_.end(), c_rep) == c_reps_.end())
            c_reps_.push_back(c_rep);
    }
    if (!sync_task.result())
        return false;
    link(c_reps_, lineage);
    return true;
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
coroutine<uint32_t, bool>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::synchronize(
    IU& unifier, IBM& local_bind_map, std::vector<uint32_t>& touched_vars) {
    for (size_t index = 0; index < touched_vars.size(); ++index) {
        auto var = touched_vars[index];

        auto var_expr = make_var_.make_var(var);
        framed_expr whnf = whnf_common_expr_.whnf({var_expr, 0});

        if (var_expr == whnf.skeleton && whnf.frame_offset == 0) {
            co_yield var;
            continue;
        }

        auto task = unifier.unify({var_expr, 0}, whnf);
        while (!task.done()) {
            task.resume();
            if (task.has_yield()) {
                const uint32_t bound_key = task.consume_yield();
                touched_vars.push_back(bound_key);
                auto bound_expr = make_var_.make_var(bound_key);
                framed_expr image = local_bind_map.whnf({bound_expr, 0});
                const expr::var* survivor = std::get_if<expr::var>(&image.skeleton->content);
                if (survivor)
                    touched_vars.push_back(globalizer_.globalize(image.frame_offset, survivor->index));
            }
        }

        if (!task.result())
            co_return false;
    }
    co_return true;
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::link(
    const std::vector<uint32_t>& reps, const resolution_lineage* rl) {
    if (reps.empty())
        return;
    for (auto rep : reps) {
        auto& rls = rep_map_[rep];
        if (std::find(rls.begin(), rls.end(), rl) != rls.end())
            continue;
        rls.push_back(rl);
        log(mhu_rep_at_insert{rep, rl});
    }
    auto& rl_reps = rl_map_[rl];
    for (auto rep : reps) {
        if (std::find(rl_reps.begin(), rl_reps.end(), rep) != rl_reps.end())
            continue;
        rl_reps.push_back(rep);
        log(mhu_rl_at_insert{rl, rep});
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
std::vector<const resolution_lineage*>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::unlink_rep(uint32_t rep) {
    if (!rep_map_.contains(rep))
        return {};

    std::vector<const resolution_lineage*> rls = std::move(rep_map_.at(rep));
    rep_map_.at(rep).clear();
    for (auto rl : rls) {
        auto& rl_reps = rl_map_.at(rl);
        std::erase(rl_reps, rep);
        log(mhu_rl_at_erase{rl, rep});
        if (rl_reps.empty())
            rl_map_.erase(rl);
    }
    for (auto rl : rls)
        log(mhu_rep_at_erase{rep, rl});
    return rls;
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
std::vector<uint32_t>
dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::unlink_resolution(
    const resolution_lineage* rl) {
    if (!rl_map_.contains(rl))
        return {};

    std::vector<uint32_t> reps = std::move(rl_map_.at(rl));
    rl_map_.erase(rl);
    for (auto rep : reps) {
        std::erase(rep_map_.at(rep), rl);
        log(mhu_rep_at_erase{rep, rl});
    }
    for (auto rep : reps)
        log(mhu_rl_at_erase{rl, rep});
    return reps;
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::remove_head(
    const resolution_lineage* rl) {
    if (!map_.contains(rl))
        return;
    head_t* captured = map_.at(rl);
    map_.erase(rl);
    log(mhu_heads_erase<IBM, IU>{rl, captured});
    unlink_resolution(rl);
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::push_frame() {
    frame_stack_.push(frame{actions_.size(), visited_.size()});
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::pop_frame() {
    const frame current = frame_stack_.top();
    frame_stack_.pop();
    for (size_t index = current.visited_begin; index < visited_.size(); ++index) {
        visit_marks_.at(visited_[index]) = 0;
        visited_[index]->pop_frame();
    }
    visited_.resize(current.visited_begin);
    while (actions_.size() > current.actions_begin) {
        undo_action(actions_.back());
        actions_.pop_back();
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::log(action_t action) {
    DEBUG_ASSERT(!frame_stack_.empty());
    actions_.push_back(std::move(action));
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::undo_action(
    const action_t& action) {
    if (std::holds_alternative<mhu_arena_emplace>(action)) {
        release_bind_map_.release(vec_.back().local_bind_map);
        vec_.pop_back();
    } else if (const auto* op = std::get_if<mhu_heads_insert<IBM, IU>>(&action)) {
        map_.erase(op->rl);
    } else if (const auto* op = std::get_if<mhu_heads_erase<IBM, IU>>(&action)) {
        map_.insert({op->rl, op->head});
    } else if (const auto* op = std::get_if<mhu_rep_at_insert>(&action)) {
        std::erase(rep_map_.at(op->rep), op->rl);
    } else if (const auto* op = std::get_if<mhu_rep_at_erase>(&action)) {
        rep_map_[op->rep].push_back(op->rl);
    } else if (const auto* op = std::get_if<mhu_rl_at_insert>(&action)) {
        auto& rl_reps = rl_map_.at(op->rl);
        std::erase(rl_reps, op->rep);
        if (rl_reps.empty())
            rl_map_.erase(op->rl);
    } else if (const auto* op = std::get_if<mhu_rl_at_erase>(&action)) {
        rl_map_[op->rl].push_back(op->rep);
    }
}

template<typename IBM, typename IBCV, typename IWCE, typename IABM, typename IRBM, typename IEBM,
         typename IMBM, typename IU, typename IUF, typename IMRL, typename IMV, typename IG, typename IGCRI>
void dbuct_mhu_elimination_generator<IBM, IBCV, IWCE, IABM, IRBM, IEBM, IMBM, IU, IUF, IMRL, IMV, IG, IGCRI>::visit(IBM* m) {
    size_t& mark = visit_marks_[m];
    if (mark == frame_stack_.size())
        return;
    mark = frame_stack_.size();
    visited_.push_back(m);
    m->push_frame();
}

#endif
