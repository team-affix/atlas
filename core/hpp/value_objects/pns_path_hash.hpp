#ifndef PNS_PATH_HASH_HPP
#define PNS_PATH_HASH_HPP

#include <cstddef>
#include "value_objects/pns_path.hpp"

struct pns_path_hash {
    size_t operator()(const pns_path& path) const noexcept;
};

#endif
