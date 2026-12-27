#include <cstddef>
#include <stdexcept>
#include <filesystem>
#include <string>
#include <unistd.h>
#include <gtest/gtest.h>
#include "infrastructure/pns_mapped_region.hpp"

namespace {

constexpr size_t k_chunk_bytes = size_t(1) << 16;
constexpr size_t k_reserved_bytes = 4 * k_chunk_bytes;

size_t count_entries(const std::string& directory) {
    size_t entries = 0;
    for ([[maybe_unused]] const auto& entry : std::filesystem::directory_iterator(directory))
        ++entries;
    return entries;
}

struct PnsMappedRegionTest : public ::testing::Test {
    std::string directory = (std::filesystem::temp_directory_path() /
                             ("pns_mapped_region_test_" + std::to_string(::getpid()))).string();
    bool made = std::filesystem::create_directories(directory);
    pns_mapped_region region{directory, k_reserved_bytes, k_chunk_bytes};

    ~PnsMappedRegionTest() override {
        std::filesystem::remove_all(directory);
    }
};

}

TEST_F(PnsMappedRegionTest, TheCacheFileIsUnlinkedOnceMade) {
    EXPECT_EQ(count_entries(directory), 0u);
}

TEST_F(PnsMappedRegionTest, ChunksAreCarvedOneAfterAnother) {
    std::byte* first = region.carve_chunk();
    std::byte* second = region.carve_chunk();
    EXPECT_EQ(second, first + k_chunk_bytes);
}

TEST_F(PnsMappedRegionTest, AnAddressIsFoundInTheChunkHoldingIt) {
    std::byte* first = region.carve_chunk();
    std::byte* second = region.carve_chunk();
    EXPECT_EQ(region.find_chunk(first), 0u);
    EXPECT_EQ(region.find_chunk(first + k_chunk_bytes - 1), 0u);
    EXPECT_EQ(region.find_chunk(second + 8), 1u);
}

TEST_F(PnsMappedRegionTest, CarvingAChunkKeepsEarlierAddressesAndTheirBytes) {
    std::byte* first = region.carve_chunk();
    first[100] = std::byte{42};
    region.carve_chunk();
    region.carve_chunk();
    EXPECT_EQ(first[100], std::byte{42});
}

TEST_F(PnsMappedRegionTest, APagedOutChunkReadsBackWhatWasWritten) {
    std::byte* chunk = region.carve_chunk();
    for (size_t offset = 0; offset < k_chunk_bytes; offset += 4096)
        chunk[offset] = static_cast<std::byte>(offset / 4096 + 1);
    region.page_out_chunk(0);
    for (size_t offset = 0; offset < k_chunk_bytes; offset += 4096)
        EXPECT_EQ(chunk[offset], static_cast<std::byte>(offset / 4096 + 1));
}

TEST_F(PnsMappedRegionTest, CarvingPastTheReservedAddressesThrows) {
    for (size_t chunk = 0; chunk < k_reserved_bytes / k_chunk_bytes; ++chunk)
        region.carve_chunk();
    EXPECT_THROW(region.carve_chunk(), std::runtime_error);
}

TEST(PnsMappedRegionDirectoryTest, ADirectoryThatDoesNotExistThrows) {
    EXPECT_THROW(pns_mapped_region("/nonexistent/pns_mapped_region", k_reserved_bytes, k_chunk_bytes),
                 std::runtime_error);
}
