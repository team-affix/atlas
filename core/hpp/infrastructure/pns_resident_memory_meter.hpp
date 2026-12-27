#ifndef PNS_RESIDENT_MEMORY_METER_HPP
#define PNS_RESIDENT_MEMORY_METER_HPP

#include <cstddef>

// Measures how many bytes of this process are resident in memory, as the operating system counts them.
struct pns_resident_memory_meter {
    pns_resident_memory_meter();
    pns_resident_memory_meter(const pns_resident_memory_meter&) = delete;
    pns_resident_memory_meter& operator=(const pns_resident_memory_meter&) = delete;
    ~pns_resident_memory_meter();

    size_t measure_resident_bytes() const;

private:
    int descriptor_;
    size_t page_bytes_;
};

#endif
