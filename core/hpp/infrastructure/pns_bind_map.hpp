#ifndef PNS_BIND_MAP_HPP
#define PNS_BIND_MAP_HPP

#include <cstdint>
#include <deque>
#include <stack>
#include <unordered_map>
#include <variant>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// The shared bindings of an episode. whnf never rewrites a binding, so a chain like X -> Y -> a stays readable one
// binding at a time through find. Popping a frame removes the bindings made since it was pushed.
template<typename IGlobalize>
struct pns_bind_map {
    pns_bind_map(IGlobalize& globalizer);
    void bind(uint32_t global_key, framed_expr value);
    framed_expr whnf(framed_expr fe) const;
    const framed_expr* find(uint32_t global_key) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::vector<uint32_t> bound_keys_;
    };

    using map_t = std::unordered_map<uint32_t, framed_expr>;

    IGlobalize& globalizer_;
    map_t bindings_;
    std::stack<frame> frame_stack_;
};

#define PNS_BIND_MAP_TEMPLATE template<typename IGlobalize>
#define PNS_BIND_MAP          pns_bind_map<IGlobalize>

PNS_BIND_MAP_TEMPLATE
PNS_BIND_MAP::pns_bind_map(IGlobalize& globalizer)
    : globalizer_(globalizer)
    , bindings_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

PNS_BIND_MAP_TEMPLATE
void PNS_BIND_MAP::bind(uint32_t global_key, framed_expr value) {
    DEBUG_ASSERT(
        !std::holds_alternative<expr::var>(value.skeleton->content)
        || global_key > globalizer_.globalize(
               value.frame_offset,
               std::get<expr::var>(value.skeleton->content).index));
    const bool inserted = bindings_.insert({global_key, value}).second;
    DEBUG_ASSERT(inserted);
    frame_stack_.top().bound_keys_.push_back(global_key);
}

PNS_BIND_MAP_TEMPLATE
framed_expr PNS_BIND_MAP::whnf(framed_expr fe) const {
    while (std::holds_alternative<expr::var>(fe.skeleton->content)) {
        const uint32_t global_key = globalizer_.globalize(
            fe.frame_offset, std::get<expr::var>(fe.skeleton->content).index);
        const auto it = bindings_.find(global_key);
        if (it == bindings_.end())
            break;
        fe = it->second;
    }
    return fe;
}

PNS_BIND_MAP_TEMPLATE
const framed_expr* PNS_BIND_MAP::find(uint32_t global_key) const {
    const auto it = bindings_.find(global_key);
    if (it == bindings_.end())
        return nullptr;
    return &it->second;
}

PNS_BIND_MAP_TEMPLATE
void PNS_BIND_MAP::push_frame() {
    frame_stack_.push(frame{});
}

PNS_BIND_MAP_TEMPLATE
void PNS_BIND_MAP::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    for (const uint32_t global_key : frame_stack_.top().bound_keys_)
        bindings_.erase(global_key);
    frame_stack_.pop();
}

#undef PNS_BIND_MAP
#undef PNS_BIND_MAP_TEMPLATE

#endif
