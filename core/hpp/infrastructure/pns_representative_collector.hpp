#ifndef PNS_REPRESENTATIVE_COLLECTOR_HPP
#define PNS_REPRESENTATIVE_COLLECTOR_HPP

#include <cstdint>
#include <algorithm>
#include <variant>
#include <vector>
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"

// Collects the unbound variables an expression reaches through the shared bindings, at any functor depth, by their
// global keys, sorted with no repeats.
template<typename IWhnf, typename IGlobalize>
struct pns_representative_collector {
    pns_representative_collector(IWhnf& whnf, IGlobalize& globalize);
    std::vector<uint32_t> collect_representatives(framed_expr fe) const;

private:
    using representative_list_t = std::vector<uint32_t>;

    void collect_into(framed_expr fe, representative_list_t& representatives) const;

    IWhnf& whnf_;
    IGlobalize& globalize_;
};

#define PNS_REPRESENTATIVE_COLLECTOR_TEMPLATE template<typename IWhnf, typename IGlobalize>
#define PNS_REPRESENTATIVE_COLLECTOR          pns_representative_collector<IWhnf, IGlobalize>

PNS_REPRESENTATIVE_COLLECTOR_TEMPLATE
PNS_REPRESENTATIVE_COLLECTOR::pns_representative_collector(IWhnf& whnf, IGlobalize& globalize)
    : whnf_(whnf)
    , globalize_(globalize) {}

PNS_REPRESENTATIVE_COLLECTOR_TEMPLATE
std::vector<uint32_t> PNS_REPRESENTATIVE_COLLECTOR::collect_representatives(framed_expr fe) const {
    representative_list_t representatives;
    collect_into(fe, representatives);
    std::sort(representatives.begin(), representatives.end());
    representatives.erase(std::unique(representatives.begin(), representatives.end()), representatives.end());
    return representatives;
}

PNS_REPRESENTATIVE_COLLECTOR_TEMPLATE
void PNS_REPRESENTATIVE_COLLECTOR::collect_into(framed_expr fe, representative_list_t& representatives) const {
    const framed_expr resolved = whnf_.whnf(fe);
    if (const expr::var* var = std::get_if<expr::var>(&resolved.skeleton->content)) {
        representatives.push_back(globalize_.globalize(resolved.frame_offset, var->index));
        return;
    }
    for (const expr* arg : std::get<expr::functor>(resolved.skeleton->content).args)
        collect_into(framed_expr{arg, resolved.frame_offset}, representatives);
}

#undef PNS_REPRESENTATIVE_COLLECTOR
#undef PNS_REPRESENTATIVE_COLLECTOR_TEMPLATE

#endif
