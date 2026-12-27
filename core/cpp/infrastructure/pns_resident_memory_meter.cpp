#include "infrastructure/pns_resident_memory_meter.hpp"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <unistd.h>

pns_resident_memory_meter::pns_resident_memory_meter()
    : descriptor_(::open("/proc/self/statm", O_RDONLY))
    , page_bytes_(static_cast<size_t>(::sysconf(_SC_PAGESIZE))) {
    if (descriptor_ < 0)
        throw std::runtime_error(std::string("resident memory meter: cannot open /proc/self/statm: ") +
                                 std::strerror(errno));
}

pns_resident_memory_meter::~pns_resident_memory_meter() {
    ::close(descriptor_);
}

size_t pns_resident_memory_meter::measure_resident_bytes() const {
    char text[128];
    const ssize_t read_bytes = ::pread(descriptor_, text, sizeof(text) - 1, 0);
    if (read_bytes <= 0)
        throw std::runtime_error("resident memory meter: cannot read /proc/self/statm");
    text[read_bytes] = '\0';
    char* after_size = nullptr;
    std::strtoull(text, &after_size, 10);
    const size_t resident_pages = std::strtoull(after_size, nullptr, 10);
    return resident_pages * page_bytes_;
}
