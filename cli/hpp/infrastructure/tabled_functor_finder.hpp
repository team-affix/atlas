#ifndef TABLED_FUNCTOR_FINDER_HPP
#define TABLED_FUNCTOR_FINDER_HPP

#include <cstdint>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

// Finds the ids of the functors a user asked to table: every functor of the program, or the ones named. A name the
// program does not use throws std::runtime_error.
struct tabled_functor_finder {
    std::unordered_set<uint32_t> find_tabled_functors(const std::vector<std::string>& names, bool table_all,
                                                      const std::map<std::string, uint32_t>& functor_ids) const;
};

#endif
