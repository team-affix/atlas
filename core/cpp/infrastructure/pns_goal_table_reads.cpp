#include "infrastructure/pns_goal_table_reads.hpp"
#include "debug_assert.hpp"

pns_goal_table_reads::pns_goal_table_reads()
    : reads_()
    , recorded_goals_()
    , frame_starts_() {}

void pns_goal_table_reads::record_table_read(const goal_lineage* gl, pns_table_read read) {
    const bool inserted = reads_.insert({gl, read}).second;
    DEBUG_ASSERT(inserted);
    recorded_goals_.push_back(gl);
}

const pns_table_read* pns_goal_table_reads::find_table_read(const goal_lineage* gl) const {
    const auto it = reads_.find(gl);
    if (it == reads_.end())
        return nullptr;
    return &it->second;
}

void pns_goal_table_reads::push_frame() {
    frame_starts_.push_back(recorded_goals_.size());
}

void pns_goal_table_reads::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (recorded_goals_.size() > frame_start) {
        reads_.erase(recorded_goals_.back());
        recorded_goals_.pop_back();
    }
    frame_starts_.pop_back();
}
