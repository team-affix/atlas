#include "infrastructure/pns_path_cursor.hpp"

pns_path_cursor::pns_path_cursor()
    : current_(nullptr)
    , saved_() {}

const pns_path* pns_path_cursor::current() const {
    return current_;
}

void pns_path_cursor::move_to(const pns_path* path) {
    current_ = path;
}

void pns_path_cursor::push_frame() {
    saved_.push(current_);
}

void pns_path_cursor::pop_frame() {
    DEBUG_ASSERT(!saved_.empty());
    current_ = saved_.top();
    saved_.pop();
}
