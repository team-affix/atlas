#ifndef PNS_UNIT_GOAL_AGE_INDEX_HPP
#define PNS_UNIT_GOAL_AGE_INDEX_HPP

#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <stack>
#include <unordered_map>
#include "value_objects/lineage.hpp"
#include "value_objects/unit_goal_age_index_action.hpp"
#include "debug_assert.hpp"

// The goals that only one rule fits right now, by how long each has been one. push() adds a goal as the newest, and
// does nothing for a goal already held. try_erase() takes a goal out if it is held. oldest() gives the goal held
// longest. A goal erased and pushed again is the newest. Popping a frame undoes what was done since it was pushed: a
// goal whose erase is undone is held again with the age it had.
struct pns_unit_goal_age_index {
    pns_unit_goal_age_index();
    void push(const goal_lineage* gl);
    void try_erase(const goal_lineage* gl);
    std::optional<const goal_lineage*> oldest() const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::list<unit_goal_age_index_action> actions_;
    };

    using goal_by_age_t = std::map<uint64_t, const goal_lineage*>;
    using age_by_goal_t = std::unordered_map<const goal_lineage*, uint64_t>;

    void log(unit_goal_age_index_action action);
    void undo_action(const unit_goal_age_index_action& action);

    goal_by_age_t goal_by_age_;
    age_by_goal_t age_by_goal_;
    uint64_t next_age_;
    std::stack<frame> frame_stack_;
};

#endif
