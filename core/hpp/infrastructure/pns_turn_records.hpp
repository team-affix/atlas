#ifndef PNS_TURN_RECORDS_HPP
#define PNS_TURN_RECORDS_HPP

#include <deque>
#include <stack>
#include <unordered_map>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// Maps each turn on the current path, by its path node, to its record. Path nodes of unit propagations have none.
// Popping a frame forgets the turns recorded since it was pushed.
struct pns_turn_records {
    pns_turn_records();
    void record_turn(const pns_path* node, pns_turn_record record);
    const pns_turn_record* find_turn(const pns_path* node) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<const pns_path*> recorded_nodes_;
    };

    using map_t = std::unordered_map<const pns_path*, pns_turn_record>;

    map_t records_;
    std::stack<frame> frame_stack_;
};

#endif
