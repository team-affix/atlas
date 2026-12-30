#ifndef GUIDES_HPP
#define GUIDES_HPP

#include <vector>
#include "value_objects/guide.hpp"

// Holds the guides in the order they were pushed, which is the order they are asked in.
struct guides {
    guides();
    void push(const guide& pushed);
    const std::vector<guide>& list_guides() const;

private:
    std::vector<guide> guides_;
};

#endif
