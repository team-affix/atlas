// A guide library built for another guide version, which must be refused.

#include "value_objects/guide_definition.hpp"

extern "C" const guide_definition* atlas_guide_definition() {
    static const guide_definition definition{
        .version = k_guide_version + 1,
        .create = nullptr,
        .destroy = nullptr,
        .try_choose_goal = nullptr,
        .try_choose_candidate = nullptr};
    return &definition;
}
