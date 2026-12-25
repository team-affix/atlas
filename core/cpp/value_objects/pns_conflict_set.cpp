#include "value_objects/pns_conflict_set.hpp"
#include <algorithm>
#include <functional>

pns_conflict_set pns_conflict_set::of(std::vector<const pns_path*> decisions) {
    std::sort(decisions.begin(), decisions.end(), std::less<const pns_path*>());
    decisions.erase(std::unique(decisions.begin(), decisions.end()), decisions.end());
    return pns_conflict_set{.decisions = std::move(decisions)};
}
