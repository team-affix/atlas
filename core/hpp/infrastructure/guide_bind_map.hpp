#ifndef GUIDE_BIND_MAP_HPP
#define GUIDE_BIND_MAP_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <variant>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// The bindings the guard of a guide makes, as a stack of layers over a read-only base map. A binding is written to the
// top layer. whnf follows the layers' bindings first and the base's one at a time, so the base map is never changed.
//
// Whoever may have to take bindings back opens a layer first and keeps the number of layers there were before. If
// what it tried does not hold, it drops the layers down to that number, and with them what was bound since. If it
// holds, the layer stays, under whatever is opened next. A layer is not a frame of the search: nothing of the search
// opens or drops one.
template<typename IGlobalize, typename IFindBaseBinding>
struct guide_bind_map {
    guide_bind_map(IGlobalize& globalizer, IFindBaseBinding& find_base_binding);
    void bind(uint32_t global_key, framed_expr value);
    framed_expr whnf(framed_expr fe);
    size_t open_layer();
    void drop_layers(size_t kept_layer_count);
    void clear_bindings();

private:
    using map_t = std::unordered_map<uint32_t, framed_expr>;
    using layer_t = std::vector<uint32_t>;

    IGlobalize& globalizer_;
    IFindBaseBinding& find_base_binding_;
    map_t bindings_;
    std::vector<layer_t> layers_;
};

#define GUIDE_BIND_MAP_TEMPLATE template<typename IGlobalize, typename IFindBaseBinding>
#define GUIDE_BIND_MAP          guide_bind_map<IGlobalize, IFindBaseBinding>

GUIDE_BIND_MAP_TEMPLATE
GUIDE_BIND_MAP::guide_bind_map(IGlobalize& globalizer, IFindBaseBinding& find_base_binding)
    : globalizer_(globalizer)
    , find_base_binding_(find_base_binding)
    , bindings_()
    , layers_(1) {}

GUIDE_BIND_MAP_TEMPLATE
void GUIDE_BIND_MAP::bind(uint32_t global_key, framed_expr value) {
    const bool inserted = bindings_.insert({global_key, value}).second;
    DEBUG_ASSERT(inserted);
    layers_.back().push_back(global_key);
}

GUIDE_BIND_MAP_TEMPLATE
framed_expr GUIDE_BIND_MAP::whnf(framed_expr fe) {
    while (std::holds_alternative<expr::var>(fe.skeleton->content)) {
        const uint32_t global_key = globalizer_.globalize(
            fe.frame_offset, std::get<expr::var>(fe.skeleton->content).index);
        const auto layer_it = bindings_.find(global_key);
        if (layer_it != bindings_.end()) {
            fe = layer_it->second;
            continue;
        }
        const framed_expr* base_value = find_base_binding_.find(global_key);
        if (base_value == nullptr)
            break;
        fe = *base_value;
    }
    return fe;
}

// Gives the number of layers there were before this one.
GUIDE_BIND_MAP_TEMPLATE
size_t GUIDE_BIND_MAP::open_layer() {
    const size_t layer_count_before = layers_.size();
    layers_.emplace_back();
    return layer_count_before;
}

GUIDE_BIND_MAP_TEMPLATE
void GUIDE_BIND_MAP::drop_layers(size_t kept_layer_count) {
    DEBUG_ASSERT(kept_layer_count >= 1 && kept_layer_count <= layers_.size());
    while (layers_.size() > kept_layer_count) {
        for (const uint32_t global_key : layers_.back())
            bindings_.erase(global_key);
        layers_.pop_back();
    }
}

GUIDE_BIND_MAP_TEMPLATE
void GUIDE_BIND_MAP::clear_bindings() {
    bindings_.clear();
    layers_.assign(1, layer_t{});
}

#undef GUIDE_BIND_MAP
#undef GUIDE_BIND_MAP_TEMPLATE

#endif
