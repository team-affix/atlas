#ifndef UNRULY_GUIDE_HPP
#define UNRULY_GUIDE_HPP

#include <cstddef>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <vector>
#include "infrastructure/guide_definition_maker.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/solver_view.hpp"

// A guide that knows nothing and never gives the same advice twice for the same question, except by chance: a random
// active goal, a random candidate, and now and then no opinion. Whatever it does, a solver must find the same answers.
struct unruly_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view) {
        const std::set<const goal_lineage*>& goals = view.list_active_goals(view.maker);
        const size_t pick = rng() % (goals.size() + 1);
        if (pick == goals.size())
            return std::nullopt;
        return *std::next(goals.begin(), pick);
    }

    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*,
                                                const std::vector<rule_id>& candidates) {
        const size_t pick = rng() % (candidates.size() + 1);
        if (pick == candidates.size())
            return std::nullopt;
        return candidates[pick];
    }

    std::minstd_rand rng;
};

#endif
