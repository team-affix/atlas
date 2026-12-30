#include "infrastructure/guides.hpp"

guides::guides()
    : guides_() {}

void guides::push(const guide& pushed) {
    guides_.push_back(pushed);
}

const std::vector<guide>& guides::list_guides() const {
    return guides_;
}
