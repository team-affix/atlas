#ifndef PNS_UNTRIMMED_NOGOODS_HPP
#define PNS_UNTRIMMED_NOGOODS_HPP

#include <optional>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Holds the nogoods learned since the last trim, so what lies below them can be trimmed once the search has retracted
// above them. pop_untrimmed takes them newest first.
struct pns_untrimmed_nogoods {
    pns_untrimmed_nogoods();
    void push_untrimmed(const pns_path* nogood);
    std::optional<const pns_path*> pop_untrimmed();

private:
    std::vector<const pns_path*> nogoods_;
};

#endif
