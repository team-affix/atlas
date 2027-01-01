#ifndef PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_HPP
#define PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_HPP

#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

// Fills a conflict-analysis slot for finding nogoods: finds the nogood and, if there is one, adds the table reads it
// was learned from to those of the conflict being analyzed.
template<typename IFindNogood, typename IGetTableReads, typename IAddTableRead>
struct pns_table_read_recording_nogood_finder {
    pns_table_read_recording_nogood_finder(const IFindNogood& find_nogood_in_store,
                                           const IGetTableReads& get_table_reads,
                                           IAddTableRead& add_table_read);
    const pns_conflict_set* find_nogood(const pns_path* path);

private:
    const IFindNogood& find_nogood_in_store_;
    const IGetTableReads& get_table_reads_;
    IAddTableRead& add_table_read_;
};

#define PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_TEMPLATE \
    template<typename IFindNogood, typename IGetTableReads, typename IAddTableRead>
#define PNS_TABLE_READ_RECORDING_NOGOOD_FINDER \
    pns_table_read_recording_nogood_finder<IFindNogood, IGetTableReads, IAddTableRead>

PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_TEMPLATE
PNS_TABLE_READ_RECORDING_NOGOOD_FINDER::pns_table_read_recording_nogood_finder(
    const IFindNogood& find_nogood_in_store,
    const IGetTableReads& get_table_reads,
    IAddTableRead& add_table_read)
    : find_nogood_in_store_(find_nogood_in_store)
    , get_table_reads_(get_table_reads)
    , add_table_read_(add_table_read) {}

PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_TEMPLATE
const pns_conflict_set* PNS_TABLE_READ_RECORDING_NOGOOD_FINDER::find_nogood(const pns_path* path) {
    const pns_conflict_set* nogood = find_nogood_in_store_.find_nogood(path);
    if (nogood == nullptr)
        return nullptr;
    for (const pns_table_read& read : get_table_reads_.get_table_reads(path))
        add_table_read_.add_table_read(read);
    return nogood;
}

#undef PNS_TABLE_READ_RECORDING_NOGOOD_FINDER
#undef PNS_TABLE_READ_RECORDING_NOGOOD_FINDER_TEMPLATE

#endif
