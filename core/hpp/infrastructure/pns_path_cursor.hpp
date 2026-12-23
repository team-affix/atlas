#ifndef PNS_PATH_CURSOR_HPP
#define PNS_PATH_CURSOR_HPP

#include <deque>
#include <stack>
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Holds the path node the search is at. Popping a frame returns it to where the frame was pushed.
struct pns_path_cursor {
    pns_path_cursor();
    const pns_path* current() const;
    void move_to(const pns_path* path);

    void push_frame();
    void pop_frame();

private:
    const pns_path* current_;
    std::stack<const pns_path*> saved_;
};

#endif
