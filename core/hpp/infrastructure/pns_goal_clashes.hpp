#ifndef PNS_GOAL_CLASHES_HPP
#define PNS_GOAL_CLASHES_HPP

#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "debug_assert.hpp"

// Lists, per goal, the clashes of its candidates that unification eliminated. Popping a frame forgets the clashes
// added since it was pushed.
struct pns_goal_clashes {
    pns_goal_clashes();
    void add_clash(const goal_lineage* gl, pns_clash clash);
    const std::vector<pns_clash>& get_clashes(const goal_lineage* gl) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<const goal_lineage*> added_to_;
    };

    using list_t = std::vector<pns_clash>;
    using map_t = std::unordered_map<const goal_lineage*, list_t>;

    map_t clashes_;
    list_t none_;
    std::stack<frame> frame_stack_;
};

#endif
