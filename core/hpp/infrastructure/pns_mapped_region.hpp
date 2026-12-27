#ifndef PNS_MAPPED_REGION_HPP
#define PNS_MAPPED_REGION_HPP

#include <cstddef>
#include <string>

// Memory backed by a file in a directory, handed out in fixed-size chunks. The file is unlinked as soon as it is made,
// so nothing is left behind once the region is destroyed. A range of addresses is reserved up front and the file grows
// inside it, so an address into the region never changes. Each chunk's disk space is allocated when the chunk is
// carved, so a full disk is reported then, as an exception, rather than as a fault when a page is first written. The
// operating system keeps the pages in use and writes them back to the file; a chunk can be paged out, and its pages
// come back from the file when next read.
struct pns_mapped_region {
    pns_mapped_region(const std::string& directory, size_t reserved_bytes, size_t chunk_bytes);
    pns_mapped_region(const pns_mapped_region&) = delete;
    pns_mapped_region& operator=(const pns_mapped_region&) = delete;
    ~pns_mapped_region();

    std::byte* carve_chunk();
    size_t find_chunk(const void* address) const;
    void page_out_chunk(size_t chunk);

private:
    int descriptor_;
    std::byte* base_;
    size_t reserved_bytes_;
    size_t chunk_bytes_;
    size_t chunk_shift_;
    size_t chunk_count_;
};

#endif
