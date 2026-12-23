#ifndef PNS_TURN_RECORD_HPP
#define PNS_TURN_RECORD_HPP

#include <compare>
#include <cstddef>
#include <vector>
#include "value_objects/lineage.hpp"

// What a turn had: the options left after nogoods (two or more make it a decision), how many turns the path holds
// through this one, and how many of those were decisions.
struct pns_turn_record {
    std::vector<const resolution_lineage*> options;
    size_t turn_count;
    size_t decision_count;
    auto operator<=>(const pns_turn_record&) const = default;
};

#endif
