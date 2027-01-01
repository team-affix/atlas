#ifndef PNS_TABLE_READ_CLEARING_LEARNER_HPP
#define PNS_TABLE_READ_CLEARING_LEARNER_HPP

#include <optional>
#include <utility>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

// Learns from a conflict, then clears the table reads gathered while analyzing it.
template<typename ILearnNogoods, typename IClearTableReads>
struct pns_table_read_clearing_learner {
    pns_table_read_clearing_learner(ILearnNogoods& learn_nogoods, IClearTableReads& clear_table_reads);
    std::optional<const pns_path*> learn(pns_conflict_set conflict_set);

private:
    ILearnNogoods& learn_nogoods_;
    IClearTableReads& clear_table_reads_;
};

#define PNS_TABLE_READ_CLEARING_LEARNER_TEMPLATE template<typename ILearnNogoods, typename IClearTableReads>
#define PNS_TABLE_READ_CLEARING_LEARNER pns_table_read_clearing_learner<ILearnNogoods, IClearTableReads>

PNS_TABLE_READ_CLEARING_LEARNER_TEMPLATE
PNS_TABLE_READ_CLEARING_LEARNER::pns_table_read_clearing_learner(ILearnNogoods& learn_nogoods,
                                                                 IClearTableReads& clear_table_reads)
    : learn_nogoods_(learn_nogoods)
    , clear_table_reads_(clear_table_reads) {}

PNS_TABLE_READ_CLEARING_LEARNER_TEMPLATE
std::optional<const pns_path*> PNS_TABLE_READ_CLEARING_LEARNER::learn(pns_conflict_set conflict_set) {
    const std::optional<const pns_path*> retracted = learn_nogoods_.learn(std::move(conflict_set));
    clear_table_reads_.clear_table_reads();
    return retracted;
}

#undef PNS_TABLE_READ_CLEARING_LEARNER
#undef PNS_TABLE_READ_CLEARING_LEARNER_TEMPLATE

#endif
