#ifndef TERM_PATTERN_HPP
#define TERM_PATTERN_HPP

#include <optional>
#include <string>
#include <vector>

// A shape a term can have. Without a functor name it is any term, bound or not; with one, it is a term already bound to
// that functor whose arguments have the shapes in args.
struct term_pattern {
    std::optional<std::string> functor_name;
    std::vector<term_pattern> args;
    bool operator==(const term_pattern&) const = default;
};

#endif
