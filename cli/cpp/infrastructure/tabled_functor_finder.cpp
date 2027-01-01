#include "infrastructure/tabled_functor_finder.hpp"
#include <stdexcept>

std::unordered_set<uint32_t> tabled_functor_finder::find_tabled_functors(
    const std::vector<std::string>& names, bool table_all, const std::map<std::string, uint32_t>& functor_ids) const {
    std::unordered_set<uint32_t> tabled;
    for (const std::string& name : names) {
        const auto it = functor_ids.find(name);
        if (it == functor_ids.end())
            throw std::runtime_error("cannot table '" + name + "': the program does not use it");
        tabled.insert(it->second);
    }
    for (const auto& [name, id] : functor_ids) {
        if (!table_all)
            break;
        tabled.insert(id);
    }
    return tabled;
}
