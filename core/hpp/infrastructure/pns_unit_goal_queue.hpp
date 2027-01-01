#ifndef PNS_UNIT_GOAL_QUEUE_HPP
#define PNS_UNIT_GOAL_QUEUE_HPP

#include <deque>
#include <list>
#include <optional>
#include <stack>
#include "value_objects/lineage.hpp"
#include "value_objects/unit_goal_queue_action.hpp"
#include "debug_assert.hpp"

// The goals that only one rule fits, waiting to be resolved. The goal that has waited longest is popped first, so a
// chain of goals that each force the next cannot keep an older goal waiting forever. A frame undoes the pushes and
// pops made since it was pushed.
struct pns_unit_goal_queue {
    pns_unit_goal_queue();
    void push(const goal_lineage* gl);
    std::optional<const goal_lineage*> pop();
    std::optional<const goal_lineage*> find_oldest() const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::list<unit_goal_queue_action> actions_;
    };

    using queue_t = std::deque<const goal_lineage*>;

    void log(unit_goal_queue_action action);
    void undo_action(const unit_goal_queue_action& action);

    queue_t queue_;
    std::stack<frame> frame_stack_;
};

#endif
