#ifndef PNS_GOAL_CHOICE_CACHE_HPP
#define PNS_GOAL_CHOICE_CACHE_HPP

#include <unordered_map>
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Remembers, for the whole run, the goal chosen at each path the first time the search stood there, so every later
// visit resolves the same goal next.
struct pns_goal_choice_cache {
    pns_goal_choice_cache();
    void store_goal_choice(const pns_path* path, pns_goal_choice choice);
    const pns_goal_choice* find_goal_choice(const pns_path* path) const;

private:
    using map_t = std::unordered_map<const pns_path*, pns_goal_choice>;

    map_t choices_;
};

#endif
