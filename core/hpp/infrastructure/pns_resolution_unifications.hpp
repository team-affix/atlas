#ifndef PNS_RESOLUTION_UNIFICATIONS_HPP
#define PNS_RESOLUTION_UNIFICATIONS_HPP

#include <unordered_map>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"
#include "debug_assert.hpp"

// Maps each resolution on the current path, by its path node, to the goal and head it unified. Popping a frame
// forgets the unifications recorded since it was pushed.
struct pns_resolution_unifications {
    pns_resolution_unifications();
    void record_unification(const pns_path* node, pns_resolution_unification unification);
    const pns_resolution_unification& find_unification(const pns_path* node) const;

    void push_frame();
    void pop_frame();

private:
    using map_t = std::unordered_map<const pns_path*, pns_resolution_unification>;

    map_t unifications_;
    std::vector<const pns_path*> recorded_nodes_;
    std::vector<size_t> frame_starts_;
};

#endif
