#ifndef PNS_BASE_READ_RECORDER_HPP
#define PNS_BASE_READ_RECORDER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/framed_expr.hpp"

// Finds bindings through the wrapped map and records the key of each binding found.
template<typename IFindBinding>
struct pns_base_read_recorder {
    pns_base_read_recorder(IFindBinding& find_binding);
    const framed_expr* find(uint32_t global_key);
    const std::vector<uint32_t>& get_reads() const;
    void clear_reads();

private:
    IFindBinding& find_binding_;
    std::vector<uint32_t> reads_;
};

#define PNS_BASE_READ_RECORDER_TEMPLATE template<typename IFindBinding>
#define PNS_BASE_READ_RECORDER          pns_base_read_recorder<IFindBinding>

PNS_BASE_READ_RECORDER_TEMPLATE
PNS_BASE_READ_RECORDER::pns_base_read_recorder(IFindBinding& find_binding)
    : find_binding_(find_binding)
    , reads_() {}

PNS_BASE_READ_RECORDER_TEMPLATE
const framed_expr* PNS_BASE_READ_RECORDER::find(uint32_t global_key) {
    const framed_expr* found = find_binding_.find(global_key);
    if (found == nullptr)
        return nullptr;
    reads_.push_back(global_key);
    return found;
}

PNS_BASE_READ_RECORDER_TEMPLATE
const std::vector<uint32_t>& PNS_BASE_READ_RECORDER::get_reads() const {
    return reads_;
}

PNS_BASE_READ_RECORDER_TEMPLATE
void PNS_BASE_READ_RECORDER::clear_reads() {
    reads_.clear();
}

#undef PNS_BASE_READ_RECORDER
#undef PNS_BASE_READ_RECORDER_TEMPLATE

#endif
