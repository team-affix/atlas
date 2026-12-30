#include "infrastructure/pns_known_answers.hpp"

pns_known_answers::pns_known_answers()
    : known_() {}

void pns_known_answers::insert_known_answer(const expr* call, const expr* answer) {
    known_.insert({call, answer});
}

bool pns_known_answers::is_known_answer(const expr* call, const expr* answer) const {
    return known_.contains({call, answer});
}
