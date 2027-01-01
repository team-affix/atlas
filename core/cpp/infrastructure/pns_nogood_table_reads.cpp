#include "infrastructure/pns_nogood_table_reads.hpp"
#include <utility>

pns_nogood_table_reads::pns_nogood_table_reads()
    : reads_()
    , none_() {}

void pns_nogood_table_reads::set_table_reads(const pns_path* nogood, std::vector<pns_table_read> reads) {
    if (reads.empty()) {
        reads_.erase(nogood);
        return;
    }
    reads_[nogood] = std::move(reads);
}

const std::vector<pns_table_read>& pns_nogood_table_reads::get_table_reads(const pns_path* nogood) const {
    const auto it = reads_.find(nogood);
    if (it == reads_.end())
        return none_;
    return it->second;
}
