#ifndef PNS_TABLED_FUNCTORS_HPP
#define PNS_TABLED_FUNCTORS_HPP

#include <cstdint>
#include <unordered_set>

// Holds the functors whose goals a tabling search answers from tables.
struct pns_tabled_functors {
    pns_tabled_functors(std::unordered_set<uint32_t> functors);
    bool is_tabled_functor(uint32_t functor_id) const;

private:
    std::unordered_set<uint32_t> functors_;
};

#endif
