#ifndef PNS_KNOWN_ANSWERS_HPP
#define PNS_KNOWN_ANSWERS_HPP

#include <set>
#include <utility>
#include "value_objects/expr.hpp"

// Holds which expressions each table already has as answers. Expressions are interned, so equal answers are one
// pointer.
struct pns_known_answers {
    pns_known_answers();
    void insert_known_answer(const expr* call, const expr* answer);
    bool is_known_answer(const expr* call, const expr* answer) const;

private:
    using set_t = std::set<std::pair<const expr*, const expr*>>;

    set_t known_;
};

#endif
