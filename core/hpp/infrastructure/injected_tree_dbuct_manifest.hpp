#ifndef INJECTED_TREE_DBUCT_MANIFEST_HPP
#define INJECTED_TREE_DBUCT_MANIFEST_HPP

#include <cstddef>
#include <limits>
#include <random>
#include <vector>
#include "infrastructure/dbuct_chooser.hpp"
#include "infrastructure/dbuct_frame_stack.hpp"
#include "infrastructure/dbuct_frame_stack_controller.hpp"
#include "infrastructure/dbuct_terminator.hpp"
#include "infrastructure/dbuct_value_adder.hpp"
#include "infrastructure/dbuct_value_creditor.hpp"
#include "infrastructure/dbuct_value_stack.hpp"
#include "infrastructure/dbuct_value_stack_controller.hpp"
#include "infrastructure/dbuct_visit_adder.hpp"
#include "infrastructure/dbuct_visit_creditor.hpp"
#include "infrastructure/in_rollout_flag.hpp"
#include "infrastructure/random_rollout.hpp"
#include "infrastructure/last_walk_recorder.hpp"
#include "infrastructure/ucb1.hpp"
#include "infrastructure/uniform_exploration_constant.hpp"
#include "infrastructure/uniform_value_delta.hpp"
#include "infrastructure/visit_proportional_grant.hpp"
#include "value_objects/dbuct_frame.hpp"
#include "value_objects/dbuct_value_frame.hpp"
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_tree_node_id.hpp"

// DBUCT wired like trimmable_dbuct_manifest, over a tree it does not own: the walker and the visits and value tables
// are injected, so one store can fill all of them. walk_recorder remembers the node the latest walk reached.
template<typename IWalk, typename IGetVisits, typename ISetVisits, typename IGetValue, typename ISetValue>
struct injected_tree_dbuct_manifest {
    using choices_t                  = std::vector<mcts_choice>;
    using walk_recorder_t            = last_walk_recorder<IWalk>;
    using rollout_t                  = monte_carlo::random_rollout<mcts_choice, std::mt19937, choices_t, choices_t>;
    using exploration_t              = monte_carlo::uniform_exploration_constant<double>;
    using delta_t                    = monte_carlo::uniform_value_delta<double>;
    using grant_t                    = monte_carlo::visit_proportional_grant<mcts_tree_node_id, double, IGetVisits>;
    using frame_stack_t              = monte_carlo::dbuct_frame_stack<mcts_tree_node_id>;
    using visit_adder_t              = monte_carlo::dbuct_visit_adder<mcts_tree_node_id, frame_stack_t,
                                                         IGetVisits, ISetVisits>;
    using frame_stack_controller_t   = monte_carlo::dbuct_frame_stack_controller<mcts_tree_node_id,
                                                                    frame_stack_t, frame_stack_t,
                                                                    frame_stack_t, visit_adder_t>;
    using value_stack_t              = monte_carlo::dbuct_value_stack<mcts_tree_node_id, double>;
    using value_adder_t              = monte_carlo::dbuct_value_adder<mcts_tree_node_id, double, value_stack_t,
                                                         IGetValue, ISetValue>;
    using value_stack_controller_t   = monte_carlo::dbuct_value_stack_controller<mcts_tree_node_id, double,
                                                                    frame_stack_controller_t,
                                                                    frame_stack_controller_t,
                                                                    value_stack_t, value_stack_t,
                                                                    value_stack_t, value_adder_t>;
    using visit_creditor_t           = monte_carlo::dbuct_visit_creditor<visit_adder_t>;
    using value_creditor_t           = monte_carlo::dbuct_value_creditor<visit_creditor_t, value_stack_t,
                                                             value_adder_t, delta_t>;
    using policy_t                   = monte_carlo::ucb1<mcts_tree_node_id, mcts_choice, double,
                                            IGetVisits, IGetValue, walk_recorder_t,
                                            exploration_t, choices_t, choices_t>;
    using chooser_t                  = monte_carlo::dbuct_chooser<mcts_tree_node_id, mcts_choice,
                                                     IGetVisits, grant_t,
                                                     value_stack_controller_t,
                                                     frame_stack_t,
                                                     walk_recorder_t,
                                                     choices_t, choices_t,
                                                     policy_t, rollout_t,
                                                     monte_carlo::in_rollout_flag, monte_carlo::in_rollout_flag>;
    using terminator_t               = monte_carlo::dbuct_terminator<value_stack_controller_t,
                                                        frame_stack_t,
                                                        value_creditor_t,
                                                        monte_carlo::in_rollout_flag>;

    injected_tree_dbuct_manifest(IWalk& walk, IGetVisits& get_visits, ISetVisits& set_visits, IGetValue& get_value,
                                 ISetValue& set_value, std::mt19937& rnd_gen, double exploration_constant,
                                 double grant_k, mcts_tree_node_id root);

    walk_recorder_t                  walk_recorder;
    rollout_t                        rollout;
    exploration_t                    exploration_constant;
    delta_t                          delta;
    grant_t                          grant;
    frame_stack_t                    frame_stack;
    visit_adder_t                    visit_adder;
    frame_stack_controller_t         frame_stack_controller;
    value_stack_t                    value_stack;
    value_adder_t                    value_adder;
    value_stack_controller_t         value_stack_controller;
    visit_creditor_t                 visit_creditor;
    value_creditor_t                 value_creditor;
    policy_t                         policy;
    monte_carlo::in_rollout_flag     in_rollout;
    chooser_t                        chooser;
    terminator_t                     terminator;
};

#define INJECTED_TREE_DBUCT_MANIFEST_TEMPLATE \
    template<typename IWalk, typename IGetVisits, typename ISetVisits, typename IGetValue, typename ISetValue>
#define INJECTED_TREE_DBUCT_MANIFEST \
    injected_tree_dbuct_manifest<IWalk, IGetVisits, ISetVisits, IGetValue, ISetValue>

INJECTED_TREE_DBUCT_MANIFEST_TEMPLATE
INJECTED_TREE_DBUCT_MANIFEST::injected_tree_dbuct_manifest(
    IWalk& walk,
    IGetVisits& get_visits,
    ISetVisits& set_visits,
    IGetValue& get_value,
    ISetValue& set_value,
    std::mt19937& rnd_gen,
    double exploration_constant,
    double grant_k,
    mcts_tree_node_id root)
    : walk_recorder(walk)
    , rollout(rnd_gen)
    , exploration_constant(exploration_constant)
    , delta()
    , grant(get_visits, grant_k)
    , frame_stack(monte_carlo::dbuct_frame<mcts_tree_node_id>(root, std::numeric_limits<size_t>::max()))
    , visit_adder(frame_stack, get_visits, set_visits)
    , frame_stack_controller(frame_stack, frame_stack, frame_stack, visit_adder)
    , value_stack(monte_carlo::dbuct_value_frame<mcts_tree_node_id, double>(root))
    , value_adder(value_stack, get_value, set_value)
    , value_stack_controller(frame_stack_controller, frame_stack_controller,
                             value_stack, value_stack, value_stack, value_adder)
    , visit_creditor(visit_adder)
    , value_creditor(visit_creditor, value_stack, value_adder, delta)
    , policy(get_visits, get_value, walk_recorder, this->exploration_constant)
    , in_rollout()
    , chooser(get_visits, grant,
              value_stack_controller, frame_stack,
              walk_recorder, policy, rollout,
              in_rollout, in_rollout)
    , terminator(value_stack_controller, frame_stack, value_creditor, in_rollout)
{}

#undef INJECTED_TREE_DBUCT_MANIFEST
#undef INJECTED_TREE_DBUCT_MANIFEST_TEMPLATE

#endif
