#ifndef PNS_RESOLUTION_NODES_HPP
#define PNS_RESOLUTION_NODES_HPP

#include <cstddef>
#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Maps each resolution on the current path to the path node where it was made. Popping a frame forgets the
// resolutions recorded since it was pushed.
struct pns_resolution_nodes {
    pns_resolution_nodes();
    void record_node(const resolution_lineage* rl, const pns_path* node);
    const pns_path* find_node(const resolution_lineage* rl) const;
    size_t resolution_count() const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<const resolution_lineage*> recorded_resolutions_;
    };

    using map_t = std::unordered_map<const resolution_lineage*, const pns_path*>;

    map_t nodes_;
    std::stack<frame> frame_stack_;
};

#endif
