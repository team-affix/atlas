#ifndef GUIDE_DEFINITION_HPP
#define GUIDE_DEFINITION_HPP

#include <cstdint>
#include <optional>
#include <vector>
#include "lineage.hpp"
#include "solver_view.hpp"

// Raised whenever a type that guides are compiled against changes: this one, solver_view, or what they are made of.
inline constexpr uint32_t k_guide_version = 1;

// The functions that make up a guide. create makes the guide's own state for one run, which is passed back to every
// other function, and destroy ends it. Either choice can be std::nullopt, which leaves it to the solver.
// version stays the first field, so that it can be read from a guide built against any other version.
struct guide_definition {
    uint32_t version;
    void* (*create)();
    void (*destroy)(void* guide);
    std::optional<const goal_lineage*> (*try_choose_goal)(void* guide, const solver_view& view);
    std::optional<rule_id> (*try_choose_candidate)(void* guide, const solver_view& view, const goal_lineage* gl,
                                                   const std::vector<rule_id>& candidates);
    bool operator==(const guide_definition&) const = default;
};

#endif
