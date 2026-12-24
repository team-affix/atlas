#ifndef PNS_GOAL_STATISTICS_FRAME_HUB_HPP
#define PNS_GOAL_STATISTICS_FRAME_HUB_HPP

// Pushes a frame on the turn's stores, then on the goal statistics a goal chooser reads; pops them in reverse.
template<typename IPushTurnFrame, typename IPopTurnFrame,
         typename IPushHeadEliminationCountsFrame, typename IPopHeadEliminationCountsFrame,
         typename IPushSharedRepresentativesFrame, typename IPopSharedRepresentativesFrame>
struct pns_goal_statistics_frame_hub {
    pns_goal_statistics_frame_hub(IPushTurnFrame& push_turn_frame,
                                  IPopTurnFrame& pop_turn_frame,
                                  IPushHeadEliminationCountsFrame& push_head_elimination_counts_frame,
                                  IPopHeadEliminationCountsFrame& pop_head_elimination_counts_frame,
                                  IPushSharedRepresentativesFrame& push_shared_representatives_frame,
                                  IPopSharedRepresentativesFrame& pop_shared_representatives_frame);
    void push_frame();
    void pop_frame();

private:
    IPushTurnFrame& push_turn_frame_;
    IPopTurnFrame& pop_turn_frame_;
    IPushHeadEliminationCountsFrame& push_head_elimination_counts_frame_;
    IPopHeadEliminationCountsFrame& pop_head_elimination_counts_frame_;
    IPushSharedRepresentativesFrame& push_shared_representatives_frame_;
    IPopSharedRepresentativesFrame& pop_shared_representatives_frame_;
};

#define PNS_GOAL_STATISTICS_FRAME_HUB_TEMPLATE \
    template<typename IPushTurnFrame, typename IPopTurnFrame, \
             typename IPushHeadEliminationCountsFrame, typename IPopHeadEliminationCountsFrame, \
             typename IPushSharedRepresentativesFrame, typename IPopSharedRepresentativesFrame>
#define PNS_GOAL_STATISTICS_FRAME_HUB \
    pns_goal_statistics_frame_hub<IPushTurnFrame, IPopTurnFrame, \
                                  IPushHeadEliminationCountsFrame, IPopHeadEliminationCountsFrame, \
                                  IPushSharedRepresentativesFrame, IPopSharedRepresentativesFrame>

PNS_GOAL_STATISTICS_FRAME_HUB_TEMPLATE
PNS_GOAL_STATISTICS_FRAME_HUB::pns_goal_statistics_frame_hub(
    IPushTurnFrame& push_turn_frame,
    IPopTurnFrame& pop_turn_frame,
    IPushHeadEliminationCountsFrame& push_head_elimination_counts_frame,
    IPopHeadEliminationCountsFrame& pop_head_elimination_counts_frame,
    IPushSharedRepresentativesFrame& push_shared_representatives_frame,
    IPopSharedRepresentativesFrame& pop_shared_representatives_frame)
    : push_turn_frame_(push_turn_frame)
    , pop_turn_frame_(pop_turn_frame)
    , push_head_elimination_counts_frame_(push_head_elimination_counts_frame)
    , pop_head_elimination_counts_frame_(pop_head_elimination_counts_frame)
    , push_shared_representatives_frame_(push_shared_representatives_frame)
    , pop_shared_representatives_frame_(pop_shared_representatives_frame) {}

PNS_GOAL_STATISTICS_FRAME_HUB_TEMPLATE
void PNS_GOAL_STATISTICS_FRAME_HUB::push_frame() {
    push_turn_frame_.push_frame();
    push_head_elimination_counts_frame_.push_frame();
    push_shared_representatives_frame_.push_frame();
}

PNS_GOAL_STATISTICS_FRAME_HUB_TEMPLATE
void PNS_GOAL_STATISTICS_FRAME_HUB::pop_frame() {
    pop_shared_representatives_frame_.pop_frame();
    pop_head_elimination_counts_frame_.pop_frame();
    pop_turn_frame_.pop_frame();
}

#undef PNS_GOAL_STATISTICS_FRAME_HUB
#undef PNS_GOAL_STATISTICS_FRAME_HUB_TEMPLATE

#endif
