#include "infrastructure/pns_turn_visits.hpp"

pns_turn_visits::pns_turn_visits()
    : counts_() {}

void pns_turn_visits::add_visit(const pns_path* path) {
    ++counts_[path];
}

size_t pns_turn_visits::get_visit_count(const pns_path* path) const {
    const auto it = counts_.find(path);
    if (it == counts_.end())
        return 0;
    return it->second;
}
