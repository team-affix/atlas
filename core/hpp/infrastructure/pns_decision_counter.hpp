#ifndef PNS_DECISION_COUNTER_HPP
#define PNS_DECISION_COUNTER_HPP

#include <cstddef>
#include <stack>
#include "debug_assert.hpp"

// Counts the decisions on the current path. Popping a frame restores the count it was pushed with.
struct pns_decision_counter {
    pns_decision_counter();
    void increment();
    size_t count() const;

    void push_frame();
    void pop_frame();

private:
    size_t count_;
    std::stack<size_t> saved_;
};

#endif
