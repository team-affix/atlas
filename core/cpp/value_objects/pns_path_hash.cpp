#include "value_objects/pns_path_hash.hpp"

#include <functional>

size_t pns_path_hash::operator()(const pns_path& path) const noexcept {
    size_t seed = std::hash<const pns_path*>{}(path.parent);
    seed ^= std::hash<const resolution_lineage*>{}(path.resolution) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    return seed;
}
