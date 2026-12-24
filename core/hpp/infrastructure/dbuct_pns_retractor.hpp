#ifndef DBUCT_PNS_RETRACTOR_HPP
#define DBUCT_PNS_RETRACTOR_HPP

#include <cstddef>

// Ends a DBUCT episode with a reward and retracts the search to the shallower of where DBUCT stops and a given number
// of turns. DBUCT keeps a root frame plus one frame per turn it walked in its tree, and so does the solver, so the
// solver pops frames until it is no deeper than DBUCT.
template<typename ISetValueDelta, typename ITerminate, typename IGetMctsFrameDepth, typename IBackstepMctsFrame,
         typename IGetSolverFrameDepth, typename IPopSolverFrame>
struct dbuct_pns_retractor {
    dbuct_pns_retractor(ISetValueDelta& set_value_delta,
                        ITerminate& terminate,
                        IGetMctsFrameDepth& get_mcts_frame_depth,
                        IBackstepMctsFrame& backstep_mcts_frame,
                        IGetSolverFrameDepth& get_solver_frame_depth,
                        IPopSolverFrame& pop_solver_frame);
    void retract(double reward, size_t kept_turns);

private:
    ISetValueDelta& set_value_delta_;
    ITerminate& terminate_;
    IGetMctsFrameDepth& get_mcts_frame_depth_;
    IBackstepMctsFrame& backstep_mcts_frame_;
    IGetSolverFrameDepth& get_solver_frame_depth_;
    IPopSolverFrame& pop_solver_frame_;
};

#define DBUCT_PNS_RETRACTOR_TEMPLATE                                                                            \
    template<typename ISetValueDelta, typename ITerminate, typename IGetMctsFrameDepth, typename IBackstepMctsFrame, \
             typename IGetSolverFrameDepth, typename IPopSolverFrame>
#define DBUCT_PNS_RETRACTOR                                                                                    \
    dbuct_pns_retractor<ISetValueDelta, ITerminate, IGetMctsFrameDepth, IBackstepMctsFrame, IGetSolverFrameDepth, \
                        IPopSolverFrame>

DBUCT_PNS_RETRACTOR_TEMPLATE
DBUCT_PNS_RETRACTOR::dbuct_pns_retractor(ISetValueDelta& set_value_delta,
                                         ITerminate& terminate,
                                         IGetMctsFrameDepth& get_mcts_frame_depth,
                                         IBackstepMctsFrame& backstep_mcts_frame,
                                         IGetSolverFrameDepth& get_solver_frame_depth,
                                         IPopSolverFrame& pop_solver_frame)
    : set_value_delta_(set_value_delta)
    , terminate_(terminate)
    , get_mcts_frame_depth_(get_mcts_frame_depth)
    , backstep_mcts_frame_(backstep_mcts_frame)
    , get_solver_frame_depth_(get_solver_frame_depth)
    , pop_solver_frame_(pop_solver_frame) {}

DBUCT_PNS_RETRACTOR_TEMPLATE
void DBUCT_PNS_RETRACTOR::retract(double reward, size_t kept_turns) {
    set_value_delta_.set_value(reward);
    terminate_.terminate();
    while (get_mcts_frame_depth_.size() - 1 > kept_turns)
        backstep_mcts_frame_.backstep();
    while (get_solver_frame_depth_.solver_frame_depth() > get_mcts_frame_depth_.size())
        pop_solver_frame_.pop_frame();
}

#undef DBUCT_PNS_RETRACTOR
#undef DBUCT_PNS_RETRACTOR_TEMPLATE

#endif
