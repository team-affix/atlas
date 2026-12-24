#ifndef PNS_CONFLICT_GOAL_RECORDER_HPP
#define PNS_CONFLICT_GOAL_RECORDER_HPP

#include "value_objects/lineage.hpp"
#include "debug_assert.hpp"

// Fills every conflict-detection slot: detects through the wrapped detector and remembers the last goal found in
// conflict, which conflict analysis starts from.
template<typename IDetectConflict>
struct pns_conflict_goal_recorder {
    pns_conflict_goal_recorder(IDetectConflict& detect_conflict);
    bool detect(const goal_lineage* gl);
    const goal_lineage* find_conflict_goal() const;

private:
    IDetectConflict& detect_conflict_;
    const goal_lineage* conflict_goal_;
};

#define PNS_CONFLICT_GOAL_RECORDER_TEMPLATE template<typename IDetectConflict>
#define PNS_CONFLICT_GOAL_RECORDER          pns_conflict_goal_recorder<IDetectConflict>

PNS_CONFLICT_GOAL_RECORDER_TEMPLATE
PNS_CONFLICT_GOAL_RECORDER::pns_conflict_goal_recorder(IDetectConflict& detect_conflict)
    : detect_conflict_(detect_conflict)
    , conflict_goal_(nullptr) {}

PNS_CONFLICT_GOAL_RECORDER_TEMPLATE
bool PNS_CONFLICT_GOAL_RECORDER::detect(const goal_lineage* gl) {
    if (!detect_conflict_.detect(gl))
        return false;
    conflict_goal_ = gl;
    return true;
}

PNS_CONFLICT_GOAL_RECORDER_TEMPLATE
const goal_lineage* PNS_CONFLICT_GOAL_RECORDER::find_conflict_goal() const {
    DEBUG_ASSERT(conflict_goal_ != nullptr);
    return conflict_goal_;
}

#undef PNS_CONFLICT_GOAL_RECORDER
#undef PNS_CONFLICT_GOAL_RECORDER_TEMPLATE

#endif
