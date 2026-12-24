#ifndef PNS_HEAD_ELIMINATION_COUNTS_HPP
#define PNS_HEAD_ELIMINATION_COUNTS_HPP

#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_candidate_counts.hpp"
#include "value_objects/pns_candidate_counts_assign.hpp"

// Counts, per goal, its candidates and how many of them survive head unification. Only unification eliminates a
// survivor here, never a nogood, so the counts follow from the path alone. Popping a frame undoes the counts made
// since it was pushed.
struct pns_head_elimination_counts {
    pns_head_elimination_counts();
    void count_candidate(const goal_lineage* gl);
    void count_survivor(const goal_lineage* gl);
    void count_head_elimination(const goal_lineage* gl);
    double find_survivor_fraction(const goal_lineage* gl) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<pns_candidate_counts_assign> assigns_;
    };

    using map_t = std::unordered_map<const goal_lineage*, pns_candidate_counts>;

    void assign(const goal_lineage* gl, pns_candidate_counts counts);
    void undo_action(const pns_candidate_counts_assign& action);

    map_t counts_;
    std::stack<frame> frame_stack_;
};

#endif
