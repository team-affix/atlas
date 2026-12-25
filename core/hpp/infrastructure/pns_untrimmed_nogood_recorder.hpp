#ifndef PNS_UNTRIMMED_NOGOOD_RECORDER_HPP
#define PNS_UNTRIMMED_NOGOOD_RECORDER_HPP

#include <utility>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

// Inserts a learned nogood, then records it as not yet trimmed below.
template<typename IInsertNogood, typename IPushUntrimmed>
struct pns_untrimmed_nogood_recorder {
    pns_untrimmed_nogood_recorder(IInsertNogood& insert_nogood, IPushUntrimmed& push_untrimmed);
    void insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set);

private:
    IInsertNogood& insert_nogood_;
    IPushUntrimmed& push_untrimmed_;
};

#define PNS_UNTRIMMED_NOGOOD_RECORDER_TEMPLATE template<typename IInsertNogood, typename IPushUntrimmed>
#define PNS_UNTRIMMED_NOGOOD_RECORDER          pns_untrimmed_nogood_recorder<IInsertNogood, IPushUntrimmed>

PNS_UNTRIMMED_NOGOOD_RECORDER_TEMPLATE
PNS_UNTRIMMED_NOGOOD_RECORDER::pns_untrimmed_nogood_recorder(IInsertNogood& insert_nogood,
                                                             IPushUntrimmed& push_untrimmed)
    : insert_nogood_(insert_nogood)
    , push_untrimmed_(push_untrimmed) {}

PNS_UNTRIMMED_NOGOOD_RECORDER_TEMPLATE
void PNS_UNTRIMMED_NOGOOD_RECORDER::insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set) {
    insert_nogood_.insert_nogood(nogood, std::move(conflict_set));
    push_untrimmed_.push_untrimmed(nogood);
}

#undef PNS_UNTRIMMED_NOGOOD_RECORDER
#undef PNS_UNTRIMMED_NOGOOD_RECORDER_TEMPLATE

#endif
