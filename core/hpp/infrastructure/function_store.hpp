#ifndef FUNCTION_STORE_HPP
#define FUNCTION_STORE_HPP

#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>
#include "value_objects/function_case.hpp"

// Holds the lines of each function in the order they were pushed, which is the order they are tried in. A function is
// known by the functor of its head and how many arguments it takes.
struct function_store {
    function_store();
    void push(const function_case& pushed);
    const std::vector<function_case>& list_cases(uint32_t functor_id, size_t arg_count) const;

private:
    using map_t = std::map<std::pair<uint32_t, size_t>, std::vector<function_case>>;

    map_t cases_;
    std::vector<function_case> no_cases_;
};

#endif
