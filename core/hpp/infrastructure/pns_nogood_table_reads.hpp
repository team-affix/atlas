#ifndef PNS_NOGOOD_TABLE_READS_HPP
#define PNS_NOGOOD_TABLE_READS_HPP

#include <unordered_map>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

// Holds, per nogood, the table reads it was learned from. A nogood learned without reading a table has none.
struct pns_nogood_table_reads {
    pns_nogood_table_reads();
    void set_table_reads(const pns_path* nogood, std::vector<pns_table_read> reads);
    const std::vector<pns_table_read>& get_table_reads(const pns_path* nogood) const;

private:
    using list_t = std::vector<pns_table_read>;
    using map_t = std::unordered_map<const pns_path*, list_t>;

    map_t reads_;
    list_t none_;
};

#endif
