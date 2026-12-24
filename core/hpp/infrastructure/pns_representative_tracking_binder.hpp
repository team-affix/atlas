#ifndef PNS_REPRESENTATIVE_TRACKING_BINDER_HPP
#define PNS_REPRESENTATIVE_TRACKING_BINDER_HPP

#include <cstdint>
#include "value_objects/framed_expr.hpp"

// Fills MHU's shared-binding slot: makes the binding, then tells the representative tracker about it.
template<typename IBindSharedVar, typename ITrackBinding>
struct pns_representative_tracking_binder {
    pns_representative_tracking_binder(IBindSharedVar& bind_shared_var, ITrackBinding& track_binding);
    void bind(uint32_t global_key, framed_expr value);

private:
    IBindSharedVar& bind_shared_var_;
    ITrackBinding& track_binding_;
};

#define PNS_REPRESENTATIVE_TRACKING_BINDER_TEMPLATE template<typename IBindSharedVar, typename ITrackBinding>
#define PNS_REPRESENTATIVE_TRACKING_BINDER          pns_representative_tracking_binder<IBindSharedVar, ITrackBinding>

PNS_REPRESENTATIVE_TRACKING_BINDER_TEMPLATE
PNS_REPRESENTATIVE_TRACKING_BINDER::pns_representative_tracking_binder(IBindSharedVar& bind_shared_var,
                                                                       ITrackBinding& track_binding)
    : bind_shared_var_(bind_shared_var)
    , track_binding_(track_binding) {}

PNS_REPRESENTATIVE_TRACKING_BINDER_TEMPLATE
void PNS_REPRESENTATIVE_TRACKING_BINDER::bind(uint32_t global_key, framed_expr value) {
    bind_shared_var_.bind(global_key, value);
    track_binding_.track_binding(global_key, value);
}

#undef PNS_REPRESENTATIVE_TRACKING_BINDER
#undef PNS_REPRESENTATIVE_TRACKING_BINDER_TEMPLATE

#endif
