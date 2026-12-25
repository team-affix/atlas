#ifndef PNS_SHARED_BINDER_HPP
#define PNS_SHARED_BINDER_HPP

#include <cstdint>
#include "value_objects/framed_expr.hpp"

// Makes one shared binding: records it as made, for conflict analysis to read link by link, and binds it in the map
// that resolves variables during search.
template<typename IRecordBinding, typename IBindVar>
struct pns_shared_binder {
    pns_shared_binder(IRecordBinding& record_binding, IBindVar& bind_var);
    void bind(uint32_t global_key, framed_expr value);

private:
    IRecordBinding& record_binding_;
    IBindVar& bind_var_;
};

#define PNS_SHARED_BINDER_TEMPLATE template<typename IRecordBinding, typename IBindVar>
#define PNS_SHARED_BINDER          pns_shared_binder<IRecordBinding, IBindVar>

PNS_SHARED_BINDER_TEMPLATE
PNS_SHARED_BINDER::pns_shared_binder(IRecordBinding& record_binding, IBindVar& bind_var)
    : record_binding_(record_binding)
    , bind_var_(bind_var) {}

PNS_SHARED_BINDER_TEMPLATE
void PNS_SHARED_BINDER::bind(uint32_t global_key, framed_expr value) {
    record_binding_.record_binding(global_key, value);
    bind_var_.bind(global_key, value);
}

#undef PNS_SHARED_BINDER
#undef PNS_SHARED_BINDER_TEMPLATE

#endif
