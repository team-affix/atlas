#ifndef PNS_GOAL_NOGOOD_ELIMINATIONS_HPP
#define PNS_GOAL_NOGOOD_ELIMINATIONS_HPP

#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Lists, per goal, the nogoods that eliminated its candidates, each by its path node. Popping a frame forgets the
// eliminations added since it was pushed.
struct pns_goal_nogood_eliminations {
    pns_goal_nogood_eliminations();
    void add_nogood_elimination(const goal_lineage* gl, const pns_path* nogood);
    const std::vector<const pns_path*>& get_nogood_eliminations(const goal_lineage* gl) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<const goal_lineage*> added_to_;
    };

    using list_t = std::vector<const pns_path*>;
    using map_t = std::unordered_map<const goal_lineage*, list_t>;

    map_t nogoods_;
    list_t none_;
    std::stack<frame> frame_stack_;
};

#endif
