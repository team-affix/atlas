#include "infrastructure/pns_mapped_region.hpp"
#include <bit>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
#include "debug_assert.hpp"

namespace {

std::runtime_error region_error(const std::string& what) {
    return std::runtime_error("mapped region: " + what + ": " + std::strerror(errno));
}

}

pns_mapped_region::pns_mapped_region(const std::string& directory, size_t reserved_bytes, size_t chunk_bytes)
    : descriptor_(-1)
    , base_(nullptr)
    , reserved_bytes_(reserved_bytes)
    , chunk_bytes_(chunk_bytes)
    , chunk_shift_(static_cast<size_t>(std::countr_zero(chunk_bytes)))
    , chunk_count_(0) {
    DEBUG_ASSERT(std::has_single_bit(chunk_bytes));
    DEBUG_ASSERT(chunk_bytes % static_cast<size_t>(::sysconf(_SC_PAGESIZE)) == 0);
    std::string path = directory + "/atlas-cache-XXXXXX";
    descriptor_ = ::mkstemp(path.data());
    if (descriptor_ < 0)
        throw region_error("cannot create a file in " + directory);
    ::unlink(path.c_str());
    void* mapping = ::mmap(nullptr, reserved_bytes_, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE,
                           descriptor_, 0);
    if (mapping == MAP_FAILED) {
        ::close(descriptor_);
        throw region_error("cannot reserve addresses");
    }
    base_ = static_cast<std::byte*>(mapping);
}

pns_mapped_region::~pns_mapped_region() {
    ::munmap(base_, reserved_bytes_);
    ::close(descriptor_);
}

std::byte* pns_mapped_region::carve_chunk() {
    const size_t grown_bytes = (chunk_count_ + 1) * chunk_bytes_;
    if (grown_bytes > reserved_bytes_)
        throw std::runtime_error("mapped region: the reserved addresses are used up");
    const int failure = ::posix_fallocate(descriptor_, static_cast<off_t>(chunk_count_ * chunk_bytes_),
                                          static_cast<off_t>(chunk_bytes_));
    if (failure != 0) {
        errno = failure;
        throw region_error("cannot grow the file");
    }
    std::byte* chunk = base_ + chunk_count_ * chunk_bytes_;
    ++chunk_count_;
    return chunk;
}

size_t pns_mapped_region::find_chunk(const void* address) const {
    const std::byte* byte = static_cast<const std::byte*>(address);
    DEBUG_ASSERT(byte >= base_ && byte < base_ + chunk_count_ * chunk_bytes_);
    return static_cast<size_t>(byte - base_) >> chunk_shift_;
}

void pns_mapped_region::page_out_chunk(size_t chunk) {
    DEBUG_ASSERT(chunk < chunk_count_);
    std::byte* start = base_ + chunk * chunk_bytes_;
    if (::madvise(start, chunk_bytes_, MADV_PAGEOUT) == 0)
        return;
    ::madvise(start, chunk_bytes_, MADV_DONTNEED);
}
