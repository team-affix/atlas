#include "infrastructure/guide_loader.hpp"
#include <dlfcn.h>
#include <filesystem>
#include <stdexcept>
#include "debug_assert.hpp"

guide_loader::guide_loader()
    : library_(nullptr) {}

guide_loader::~guide_loader() {
    if (library_ != nullptr)
        dlclose(library_);
}

const guide_definition& guide_loader::load(const std::string& path) {
    DEBUG_ASSERT(library_ == nullptr);
    // dlopen searches the system's library folders for a name without a slash, so it is always given a full path.
    library_ = dlopen(std::filesystem::absolute(path).c_str(), RTLD_NOW | RTLD_LOCAL);
    if (library_ == nullptr)
        throw std::runtime_error("cannot open guide '" + path + "': " + dlerror());

    using get_definition_t = const guide_definition* (*)();
    const auto get_definition = reinterpret_cast<get_definition_t>(dlsym(library_, "atlas_guide_definition"));
    if (get_definition == nullptr)
        throw std::runtime_error("'" + path + "' is not a guide: it does not use ATLAS_GUIDE");

    const guide_definition* definition = get_definition();
    if (definition->version != k_guide_version)
        throw std::runtime_error("guide '" + path + "' was built for guide version "
                                 + std::to_string(definition->version) + ", but this Atlas uses version "
                                 + std::to_string(k_guide_version) + ": rebuild the guide");
    return *definition;
}
