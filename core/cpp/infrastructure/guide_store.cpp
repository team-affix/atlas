#include "infrastructure/guide_store.hpp"

guide_store::guide_store()
    : guides_() {}

void guide_store::push(const guide& pushed) {
    guides_.push_back(pushed);
}

const std::vector<guide>& guide_store::list_guides() const {
    return guides_;
}
