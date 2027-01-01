#include "infrastructure/pns_unit_goal_queue.hpp"

pns_unit_goal_queue::pns_unit_goal_queue() : frame_stack_(std::deque<frame>{frame{}}) {}

void pns_unit_goal_queue::push(const goal_lineage* gl) {
    queue_.push_back(gl);
    log(queue_push_goal{gl});
}

std::optional<const goal_lineage*> pns_unit_goal_queue::pop() {
    if (queue_.empty())
        return std::nullopt;
    const goal_lineage* gl = queue_.front();
    queue_.pop_front();
    log(queue_pop_goal{gl});
    return gl;
}

std::optional<const goal_lineage*> pns_unit_goal_queue::find_oldest() const {
    if (queue_.empty())
        return std::nullopt;
    return queue_.front();
}

void pns_unit_goal_queue::push_frame() { frame_stack_.push(frame{}); }

void pns_unit_goal_queue::pop_frame() {
    auto current = std::move(frame_stack_.top());
    frame_stack_.pop();
    for (auto it = current.actions_.rbegin(); it != current.actions_.rend(); ++it)
        undo_action(*it);
}

void pns_unit_goal_queue::log(unit_goal_queue_action action) {
    DEBUG_ASSERT(!frame_stack_.empty());
    frame_stack_.top().actions_.push_back(std::move(action));
}

void pns_unit_goal_queue::undo_action(const unit_goal_queue_action& action) {
    if (std::holds_alternative<queue_push_goal>(action)) {
        queue_.pop_back();
        return;
    }
    queue_.push_front(std::get<queue_pop_goal>(action).gl);
}
