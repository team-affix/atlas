#ifndef PNS_BINDING_HORIZON_HPP
#define PNS_BINDING_HORIZON_HPP

#include <cstddef>
#include <cstdint>
#include "value_objects/framed_expr.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Finds the shared bindings made up to a path node of the current path: a binding is found only if the node that
// owns it is no deeper than the horizon node. nullptr as the horizon is the root, where no binding is found.
template<typename IFindBinding, typename IFindBindingOwner>
struct pns_binding_horizon {
    pns_binding_horizon(IFindBinding& find_binding, IFindBindingOwner& find_binding_owner);
    void set_horizon(const pns_path* node);
    const framed_expr* find(uint32_t global_key);

private:
    IFindBinding& find_binding_;
    IFindBindingOwner& find_binding_owner_;
    size_t horizon_depth_;
};

#define PNS_BINDING_HORIZON_TEMPLATE template<typename IFindBinding, typename IFindBindingOwner>
#define PNS_BINDING_HORIZON          pns_binding_horizon<IFindBinding, IFindBindingOwner>

PNS_BINDING_HORIZON_TEMPLATE
PNS_BINDING_HORIZON::pns_binding_horizon(IFindBinding& find_binding, IFindBindingOwner& find_binding_owner)
    : find_binding_(find_binding)
    , find_binding_owner_(find_binding_owner)
    , horizon_depth_(0) {}

PNS_BINDING_HORIZON_TEMPLATE
void PNS_BINDING_HORIZON::set_horizon(const pns_path* node) {
    if (node == nullptr) {
        horizon_depth_ = 0;
        return;
    }
    horizon_depth_ = node->depth;
}

PNS_BINDING_HORIZON_TEMPLATE
const framed_expr* PNS_BINDING_HORIZON::find(uint32_t global_key) {
    const framed_expr* binding = find_binding_.find(global_key);
    if (binding == nullptr)
        return nullptr;
    const pns_path* owner = find_binding_owner_.find_owner(global_key);
    DEBUG_ASSERT(owner != nullptr);
    const bool beyond_horizon = owner->depth > horizon_depth_;
    if (beyond_horizon)
        return nullptr;
    return binding;
}

#undef PNS_BINDING_HORIZON
#undef PNS_BINDING_HORIZON_TEMPLATE

#endif
