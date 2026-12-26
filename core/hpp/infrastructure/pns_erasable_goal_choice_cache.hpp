#ifndef PNS_ERASABLE_GOAL_CHOICE_CACHE_HPP
#define PNS_ERASABLE_GOAL_CHOICE_CACHE_HPP

#include <unordered_map>
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Remembers the goal chosen at each path the first time the search stood there, like pns_goal_choice_cache, until the
// path is erased. Erasing a path that holds no choice does nothing.
struct pns_erasable_goal_choice_cache {
    pns_erasable_goal_choice_cache();
    void store_goal_choice(const pns_path* path, pns_goal_choice choice);
    const pns_goal_choice* find_goal_choice(const pns_path* path) const;
    void erase_goal_choice(const pns_path* path);

private:
    using map_t = std::unordered_map<const pns_path*, pns_goal_choice>;

    map_t choices_;
};

#endif
