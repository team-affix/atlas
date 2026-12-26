#include "infrastructure/pns_untrimmed_nogoods.hpp"

pns_untrimmed_nogoods::pns_untrimmed_nogoods()
    : nogoods_() {}

void pns_untrimmed_nogoods::push_untrimmed(const pns_path* nogood) {
    DEBUG_ASSERT(nogood != nullptr);
    nogoods_.push_back(nogood);
}

std::optional<const pns_path*> pns_untrimmed_nogoods::pop_untrimmed() {
    if (nogoods_.empty())
        return std::nullopt;
    const pns_path* nogood = nogoods_.back();
    nogoods_.pop_back();
    return nogood;
}
