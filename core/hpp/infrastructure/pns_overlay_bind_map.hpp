#ifndef PNS_OVERLAY_BIND_MAP_HPP
#define PNS_OVERLAY_BIND_MAP_HPP

#include <cstdint>
#include <unordered_map>
#include <variant>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// Scratch bindings layered over a read-only base map. Binding writes to the scratch; whnf follows scratch bindings
// first and base bindings one at a time, so the base map is never changed.
template<typename IGlobalize, typename IFindBaseBinding>
struct pns_overlay_bind_map {
    pns_overlay_bind_map(IGlobalize& globalizer, IFindBaseBinding& find_base_binding);
    void bind(uint32_t global_key, framed_expr value);
    void unbind(uint32_t global_key);
    framed_expr whnf(framed_expr fe);
    void clear_bindings();

private:
    using map_t = std::unordered_map<uint32_t, framed_expr>;

    IGlobalize& globalizer_;
    IFindBaseBinding& find_base_binding_;
    map_t scratch_;
};

#define PNS_OVERLAY_BIND_MAP_TEMPLATE template<typename IGlobalize, typename IFindBaseBinding>
#define PNS_OVERLAY_BIND_MAP          pns_overlay_bind_map<IGlobalize, IFindBaseBinding>

PNS_OVERLAY_BIND_MAP_TEMPLATE
PNS_OVERLAY_BIND_MAP::pns_overlay_bind_map(IGlobalize& globalizer, IFindBaseBinding& find_base_binding)
    : globalizer_(globalizer)
    , find_base_binding_(find_base_binding)
    , scratch_() {}

PNS_OVERLAY_BIND_MAP_TEMPLATE
void PNS_OVERLAY_BIND_MAP::bind(uint32_t global_key, framed_expr value) {
    const bool inserted = scratch_.insert({global_key, value}).second;
    DEBUG_ASSERT(inserted);
}

PNS_OVERLAY_BIND_MAP_TEMPLATE
void PNS_OVERLAY_BIND_MAP::unbind(uint32_t global_key) {
    const bool erased = scratch_.erase(global_key) == 1;
    DEBUG_ASSERT(erased);
}

PNS_OVERLAY_BIND_MAP_TEMPLATE
framed_expr PNS_OVERLAY_BIND_MAP::whnf(framed_expr fe) {
    while (std::holds_alternative<expr::var>(fe.skeleton->content)) {
        const uint32_t global_key = globalizer_.globalize(
            fe.frame_offset, std::get<expr::var>(fe.skeleton->content).index);
        const auto scratch_it = scratch_.find(global_key);
        if (scratch_it != scratch_.end()) {
            fe = scratch_it->second;
            continue;
        }
        const framed_expr* base_value = find_base_binding_.find(global_key);
        if (base_value == nullptr)
            break;
        fe = *base_value;
    }
    return fe;
}

PNS_OVERLAY_BIND_MAP_TEMPLATE
void PNS_OVERLAY_BIND_MAP::clear_bindings() {
    scratch_.clear();
}

#undef PNS_OVERLAY_BIND_MAP
#undef PNS_OVERLAY_BIND_MAP_TEMPLATE

#endif
