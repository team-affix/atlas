#ifndef TRAILED_BIND_MAP_HPP
#define TRAILED_BIND_MAP_HPP

#include <cstddef>
#include <cstdint>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// A bind map that remembers the order its bindings were made in, so the latest ones can be taken back. Whoever may
// have to take bindings back counts them first, and later trims back to that count.
template<typename IBind, typename IUnbind, typename IWhnf>
struct trailed_bind_map {
    trailed_bind_map(IBind& bind, IUnbind& unbind, IWhnf& whnf);
    void bind(uint32_t global_key, framed_expr value);
    framed_expr whnf(framed_expr fe);
    size_t count_bindings() const;
    void trim_bindings(size_t kept_count);
    void clear_bindings();

private:
    using vec_t = std::vector<uint32_t>;

    IBind& bind_;
    IUnbind& unbind_;
    IWhnf& whnf_;
    vec_t trail_;
};

#define TRAILED_BIND_MAP_TEMPLATE template<typename IBind, typename IUnbind, typename IWhnf>
#define TRAILED_BIND_MAP          trailed_bind_map<IBind, IUnbind, IWhnf>

TRAILED_BIND_MAP_TEMPLATE
TRAILED_BIND_MAP::trailed_bind_map(IBind& bind, IUnbind& unbind, IWhnf& whnf)
    : bind_(bind)
    , unbind_(unbind)
    , whnf_(whnf)
    , trail_() {}

TRAILED_BIND_MAP_TEMPLATE
void TRAILED_BIND_MAP::bind(uint32_t global_key, framed_expr value) {
    bind_.bind(global_key, value);
    trail_.push_back(global_key);
}

TRAILED_BIND_MAP_TEMPLATE
framed_expr TRAILED_BIND_MAP::whnf(framed_expr fe) {
    return whnf_.whnf(fe);
}

TRAILED_BIND_MAP_TEMPLATE
size_t TRAILED_BIND_MAP::count_bindings() const {
    return trail_.size();
}

// Takes back the latest bindings first, down to the first kept_count.
TRAILED_BIND_MAP_TEMPLATE
void TRAILED_BIND_MAP::trim_bindings(size_t kept_count) {
    DEBUG_ASSERT(kept_count <= trail_.size());
    while (trail_.size() > kept_count) {
        unbind_.unbind(trail_.back());
        trail_.pop_back();
    }
}

TRAILED_BIND_MAP_TEMPLATE
void TRAILED_BIND_MAP::clear_bindings() {
    trim_bindings(0);
}

#undef TRAILED_BIND_MAP
#undef TRAILED_BIND_MAP_TEMPLATE

#endif
