#ifndef PNS_OLDEST_GOALS_HPP
#define PNS_OLDEST_GOALS_HPP

#include <cstddef>
#include <deque>
#include <list>
#include <map>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_oldest_goals_action.hpp"
#include "debug_assert.hpp"

// Keeps the active goals in activation order and lists them oldest first. Popping a frame undoes its inserts and erases.
struct pns_oldest_goals {
    pns_oldest_goals();
    void insert_active_goal(const goal_lineage* gl);
    void erase_active_goal(const goal_lineage* gl);
    bool is_active_goal(const goal_lineage* gl) const;
    bool empty() const;
    std::vector<const goal_lineage*> list_oldest_first() const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::list<pns_oldest_goals_action> actions_;
    };

    using order_t = std::map<size_t, const goal_lineage*>;
    using rank_map_t = std::unordered_map<const goal_lineage*, size_t>;

    void log(pns_oldest_goals_action action);
    void undo_action(const pns_oldest_goals_action& action);

    size_t next_rank_;
    order_t order_;
    rank_map_t ranks_;
    std::stack<frame> frame_stack_;
};

#endif
