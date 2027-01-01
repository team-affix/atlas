#ifndef PNS_GOAL_SHORTLIST_HPP
#define PNS_GOAL_SHORTLIST_HPP

#include <set>
#include "value_objects/lineage.hpp"

// Holds the goals a turn goal is to be chosen among: assigned by whoever narrows the goals down, listed by the turn
// chooser that picks one of them.
struct pns_goal_shortlist {
    pns_goal_shortlist();
    void assign_goals(const std::set<const goal_lineage*>& goals);
    const std::set<const goal_lineage*>& list_active_goals() const;

private:
    using set_t = std::set<const goal_lineage*>;

    set_t goals_;
};

#endif
