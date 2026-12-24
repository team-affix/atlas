#ifndef PNS_OWNER_RECORDING_BINDER_HPP
#define PNS_OWNER_RECORDING_BINDER_HPP

#include <cstdint>
#include "value_objects/framed_expr.hpp"

// Fills MHU's shared-binding slot: records the current path node as the binding's owner, then binds.
template<typename IGetCurrentPath, typename IRecordBindingOwner, typename IBindSharedVar>
struct pns_owner_recording_binder {
    pns_owner_recording_binder(IGetCurrentPath& get_current_path,
                               IRecordBindingOwner& record_binding_owner,
                               IBindSharedVar& bind_shared_var);
    void bind(uint32_t global_key, framed_expr value);

private:
    IGetCurrentPath& get_current_path_;
    IRecordBindingOwner& record_binding_owner_;
    IBindSharedVar& bind_shared_var_;
};

#define PNS_OWNER_RECORDING_BINDER_TEMPLATE \
    template<typename IGetCurrentPath, typename IRecordBindingOwner, typename IBindSharedVar>
#define PNS_OWNER_RECORDING_BINDER \
    pns_owner_recording_binder<IGetCurrentPath, IRecordBindingOwner, IBindSharedVar>

PNS_OWNER_RECORDING_BINDER_TEMPLATE
PNS_OWNER_RECORDING_BINDER::pns_owner_recording_binder(IGetCurrentPath& get_current_path,
                                                       IRecordBindingOwner& record_binding_owner,
                                                       IBindSharedVar& bind_shared_var)
    : get_current_path_(get_current_path)
    , record_binding_owner_(record_binding_owner)
    , bind_shared_var_(bind_shared_var) {}

PNS_OWNER_RECORDING_BINDER_TEMPLATE
void PNS_OWNER_RECORDING_BINDER::bind(uint32_t global_key, framed_expr value) {
    record_binding_owner_.record_owner(global_key, get_current_path_.current());
    bind_shared_var_.bind(global_key, value);
}

#undef PNS_OWNER_RECORDING_BINDER
#undef PNS_OWNER_RECORDING_BINDER_TEMPLATE

#endif
