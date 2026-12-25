#include "infrastructure/pns_erasable_goal_choice_cache.hpp"

pns_erasable_goal_choice_cache::pns_erasable_goal_choice_cache()
    : choices_() {}

void pns_erasable_goal_choice_cache::store_goal_choice(const pns_path* path, pns_goal_choice choice) {
    const bool inserted = choices_.insert({path, choice}).second;
    DEBUG_ASSERT(inserted);
}

const pns_goal_choice* pns_erasable_goal_choice_cache::find_goal_choice(const pns_path* path) const {
    const auto it = choices_.find(path);
    if (it == choices_.end())
        return nullptr;
    return &it->second;
}

void pns_erasable_goal_choice_cache::erase_goal_choice(const pns_path* path) {
    choices_.erase(path);
}
