#ifndef GUIDE_LOADER_HPP
#define GUIDE_LOADER_HPP

#include <string>
#include "value_objects/guide_definition.hpp"

// Loads a guide from a shared library (.so) made with ATLAS_GUIDE. The library stays open as long as the loader lives,
// so the loader must outlive every use of the definition. Loads one guide in its lifetime.
struct guide_loader {
    guide_loader();
    guide_loader(const guide_loader&) = delete;
    ~guide_loader();
    const guide_definition& load(const std::string& path);

private:
    void* library_;
};

#endif
