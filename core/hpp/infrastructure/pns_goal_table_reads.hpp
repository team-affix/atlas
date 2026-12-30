#ifndef PNS_GOAL_TABLE_READS_HPP
#define PNS_GOAL_TABLE_READS_HPP

#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_table_read.hpp"

// Holds, for each goal called on the current path, the table it reads and how many answers it had then. Popping a frame
// forgets the reads recorded since it was pushed.
struct pns_goal_table_reads {
    pns_goal_table_reads();
    void record_table_read(const goal_lineage* gl, pns_table_read read);
    const pns_table_read* find_table_read(const goal_lineage* gl) const;

    void push_frame();
    void pop_frame();

private:
    using map_t = std::unordered_map<const goal_lineage*, pns_table_read>;

    map_t reads_;
    std::vector<const goal_lineage*> recorded_goals_;
    std::vector<size_t> frame_starts_;
};

#endif
