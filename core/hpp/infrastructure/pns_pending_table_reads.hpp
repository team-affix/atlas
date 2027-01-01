#ifndef PNS_PENDING_TABLE_READS_HPP
#define PNS_PENDING_TABLE_READS_HPP

#include <set>
#include <vector>
#include "value_objects/pns_table_read.hpp"

// Holds the table reads that the conflict being learned from rests on, each once.
struct pns_pending_table_reads {
    pns_pending_table_reads();
    void add_table_read(pns_table_read read);
    std::vector<pns_table_read> list_table_reads() const;
    void clear_table_reads();

private:
    std::set<pns_table_read> reads_;
};

#endif
