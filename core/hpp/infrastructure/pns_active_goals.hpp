#ifndef PNS_ACTIVE_GOALS_HPP
#define PNS_ACTIVE_GOALS_HPP

#include <list>
#include <set>
#include <stack>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_active_goals_action.hpp"

// Holds the active goals. They are listed by lineage address, which stays fixed while the lineage pool is not trimmed,
// so the same goals always list in the same order. Popping a frame undoes its inserts and erases.
struct pns_active_goals {
    pns_active_goals();
    void insert_active_goal(const goal_lineage* gl);
    void erase_active_goal(const goal_lineage* gl);
    bool is_active_goal(const goal_lineage* gl) const;
    bool empty() const;
    const std::set<const goal_lineage*>& list_active_goals() const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::list<pns_active_goals_action> actions_;
    };

    using set_t = std::set<const goal_lineage*>;

    void log(pns_active_goals_action action);
    void undo_action(const pns_active_goals_action& action);

    set_t goals_;
    std::stack<frame> frame_stack_;
};

#endif
