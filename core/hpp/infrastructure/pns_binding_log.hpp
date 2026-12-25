#ifndef PNS_BINDING_LOG_HPP
#define PNS_BINDING_LOG_HPP

#include <cstdint>
#include <unordered_map>
#include <variant>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// The shared bindings of an episode exactly as they were made, for conflict analysis: a chain like X -> Y -> a stays
// readable one binding at a time through find, so each link's owner can be blamed. Nothing here resolves a variable;
// lookups during search go through a separate map. Popping a frame removes the bindings made since it was pushed.
template<typename IGlobalize>
struct pns_binding_log {
    pns_binding_log(IGlobalize& globalizer);
    void record_binding(uint32_t global_key, framed_expr value);
    const framed_expr* find(uint32_t global_key) const;

    void push_frame();
    void pop_frame();

private:
    using map_t = std::unordered_map<uint32_t, framed_expr>;

    IGlobalize& globalizer_;
    map_t bindings_;
    std::vector<uint32_t> bound_keys_;
    std::vector<size_t> frame_starts_;
};

#define PNS_BINDING_LOG_TEMPLATE template<typename IGlobalize>
#define PNS_BINDING_LOG          pns_binding_log<IGlobalize>

PNS_BINDING_LOG_TEMPLATE
PNS_BINDING_LOG::pns_binding_log(IGlobalize& globalizer)
    : globalizer_(globalizer)
    , bindings_()
    , bound_keys_()
    , frame_starts_() {}

PNS_BINDING_LOG_TEMPLATE
void PNS_BINDING_LOG::record_binding(uint32_t global_key, framed_expr value) {
    DEBUG_ASSERT(
        !std::holds_alternative<expr::var>(value.skeleton->content)
        || global_key > globalizer_.globalize(
               value.frame_offset,
               std::get<expr::var>(value.skeleton->content).index));
    const bool inserted = bindings_.insert({global_key, value}).second;
    DEBUG_ASSERT(inserted);
    bound_keys_.push_back(global_key);
}

PNS_BINDING_LOG_TEMPLATE
const framed_expr* PNS_BINDING_LOG::find(uint32_t global_key) const {
    const auto it = bindings_.find(global_key);
    if (it == bindings_.end())
        return nullptr;
    return &it->second;
}

PNS_BINDING_LOG_TEMPLATE
void PNS_BINDING_LOG::push_frame() {
    frame_starts_.push_back(bound_keys_.size());
}

PNS_BINDING_LOG_TEMPLATE
void PNS_BINDING_LOG::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (bound_keys_.size() > frame_start) {
        bindings_.erase(bound_keys_.back());
        bound_keys_.pop_back();
    }
    frame_starts_.pop_back();
}

#undef PNS_BINDING_LOG
#undef PNS_BINDING_LOG_TEMPLATE

#endif
