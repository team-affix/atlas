#ifndef PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_HPP
#define PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_HPP

#include "value_objects/lineage.hpp"

// Fills the activators' insert-active-goal slot and the deactivator's erase-active-goal slot: inserting a goal then
// tracks its representatives, and erasing one first untracks them.
template<typename IInsertActiveGoal, typename ITrackGoal, typename IUntrackGoal, typename IEraseActiveGoal>
struct pns_representative_tracking_active_goals {
    pns_representative_tracking_active_goals(IInsertActiveGoal& insert_active_goal, ITrackGoal& track_goal,
                                             IUntrackGoal& untrack_goal, IEraseActiveGoal& erase_active_goal);
    void insert_active_goal(const goal_lineage* gl);
    void erase_active_goal(const goal_lineage* gl);

private:
    IInsertActiveGoal& insert_active_goal_;
    ITrackGoal& track_goal_;
    IUntrackGoal& untrack_goal_;
    IEraseActiveGoal& erase_active_goal_;
};

#define PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_TEMPLATE \
    template<typename IInsertActiveGoal, typename ITrackGoal, typename IUntrackGoal, typename IEraseActiveGoal>
#define PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS \
    pns_representative_tracking_active_goals<IInsertActiveGoal, ITrackGoal, IUntrackGoal, IEraseActiveGoal>

PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_TEMPLATE
PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS::pns_representative_tracking_active_goals(
    IInsertActiveGoal& insert_active_goal,
    ITrackGoal& track_goal,
    IUntrackGoal& untrack_goal,
    IEraseActiveGoal& erase_active_goal)
    : insert_active_goal_(insert_active_goal)
    , track_goal_(track_goal)
    , untrack_goal_(untrack_goal)
    , erase_active_goal_(erase_active_goal) {}

PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_TEMPLATE
void PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS::insert_active_goal(const goal_lineage* gl) {
    insert_active_goal_.insert_active_goal(gl);
    track_goal_.track_goal(gl);
}

PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_TEMPLATE
void PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS::erase_active_goal(const goal_lineage* gl) {
    untrack_goal_.untrack_goal(gl);
    erase_active_goal_.erase_active_goal(gl);
}

#undef PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS
#undef PNS_REPRESENTATIVE_TRACKING_ACTIVE_GOALS_TEMPLATE

#endif
