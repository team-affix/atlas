#ifndef PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_HPP
#define PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_HPP

#include <utility>
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

// Fills the learner's insert slot: inserts the nogood, together with the table reads its conflict rests on so far.
template<typename IInsertNogood, typename IListTableReads, typename ISetTableReads>
struct pns_table_read_recording_nogood_inserter {
    pns_table_read_recording_nogood_inserter(IInsertNogood& insert_nogood_in_store,
                                             const IListTableReads& list_table_reads,
                                             ISetTableReads& set_table_reads);
    void insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set);

private:
    IInsertNogood& insert_nogood_in_store_;
    const IListTableReads& list_table_reads_;
    ISetTableReads& set_table_reads_;
};

#define PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_TEMPLATE \
    template<typename IInsertNogood, typename IListTableReads, typename ISetTableReads>
#define PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER \
    pns_table_read_recording_nogood_inserter<IInsertNogood, IListTableReads, ISetTableReads>

PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_TEMPLATE
PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER::pns_table_read_recording_nogood_inserter(
    IInsertNogood& insert_nogood_in_store,
    const IListTableReads& list_table_reads,
    ISetTableReads& set_table_reads)
    : insert_nogood_in_store_(insert_nogood_in_store)
    , list_table_reads_(list_table_reads)
    , set_table_reads_(set_table_reads) {}

PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_TEMPLATE
void PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER::insert_nogood(const pns_path* nogood, pns_conflict_set conflict_set) {
    insert_nogood_in_store_.insert_nogood(nogood, std::move(conflict_set));
    set_table_reads_.set_table_reads(nogood, list_table_reads_.list_table_reads());
}

#undef PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER
#undef PNS_TABLE_READ_RECORDING_NOGOOD_INSERTER_TEMPLATE

#endif
