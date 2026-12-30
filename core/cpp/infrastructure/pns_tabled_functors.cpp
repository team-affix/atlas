#include "infrastructure/pns_tabled_functors.hpp"
#include <utility>

pns_tabled_functors::pns_tabled_functors(std::unordered_set<uint32_t> functors)
    : functors_(std::move(functors)) {}

bool pns_tabled_functors::is_tabled_functor(uint32_t functor_id) const {
    return functors_.contains(functor_id);
}
