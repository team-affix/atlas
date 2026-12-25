#ifndef PNS_MHU_VISIT_HPP
#define PNS_MHU_VISIT_HPP

#include <compare>
#include <cstddef>

// A local bind map given a frame by pns_mhu_elimination_generator, with the frame mark it held before, so popping the
// frame can restore it.
template<typename IBindMap>
struct pns_mhu_visit {
    IBindMap* bind_map;
    size_t previous_mark;
    auto operator<=>(const pns_mhu_visit&) const = default;
};

#endif
