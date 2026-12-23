#ifndef PNS_BINDING_OWNERS_HPP
#define PNS_BINDING_OWNERS_HPP

#include <cstdint>
#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Maps each shared variable binding to its owner: the path node of the resolution that made it. Popping a frame
// forgets the owners recorded since it was pushed.
struct pns_binding_owners {
    pns_binding_owners();
    void record_owner(uint32_t global_key, const pns_path* owner);
    const pns_path* find_owner(uint32_t global_key) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<uint32_t> recorded_keys_;
    };

    using map_t = std::unordered_map<uint32_t, const pns_path*>;

    map_t owners_;
    std::stack<frame> frame_stack_;
};

#endif
