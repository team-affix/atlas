#ifndef PNS_TURN_VISITS_HPP
#define PNS_TURN_VISITS_HPP

#include <cstddef>
#include <unordered_map>
#include "value_objects/pns_path.hpp"

// Counts, for the whole run, how many times the turn at each path has been taken.
struct pns_turn_visits {
    pns_turn_visits();
    void add_visit(const pns_path* path);
    size_t get_visit_count(const pns_path* path) const;

private:
    using map_t = std::unordered_map<const pns_path*, size_t>;

    map_t counts_;
};

#endif
