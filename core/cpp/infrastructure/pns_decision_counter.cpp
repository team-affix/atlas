#include "infrastructure/pns_decision_counter.hpp"

pns_decision_counter::pns_decision_counter()
    : count_(0)
    , saved_() {}

void pns_decision_counter::increment() {
    ++count_;
}

size_t pns_decision_counter::count() const {
    return count_;
}

void pns_decision_counter::push_frame() {
    saved_.push(count_);
}

void pns_decision_counter::pop_frame() {
    DEBUG_ASSERT(!saved_.empty());
    count_ = saved_.top();
    saved_.pop();
}
