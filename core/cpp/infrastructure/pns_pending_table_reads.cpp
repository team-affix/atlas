#include "infrastructure/pns_pending_table_reads.hpp"

pns_pending_table_reads::pns_pending_table_reads()
    : reads_() {}

void pns_pending_table_reads::add_table_read(pns_table_read read) {
    reads_.insert(read);
}

std::vector<pns_table_read> pns_pending_table_reads::list_table_reads() const {
    return std::vector<pns_table_read>(reads_.begin(), reads_.end());
}

void pns_pending_table_reads::clear_table_reads() {
    reads_.clear();
}
