#ifndef PNS_CURRENT_NOGOOD_FINDER_HPP
#define PNS_CURRENT_NOGOOD_FINDER_HPP

#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

// Finds a path's nogood if it still stands: every table it was learned from must hold no more answers than it was
// read with. A nogood whose table has grown since is passed over, so its path is searched again.
template<typename IFindNogood, typename IGetTableReads, typename IGetAnswers>
struct pns_current_nogood_finder {
    pns_current_nogood_finder(const IFindNogood& find_nogood_in_store,
                              const IGetTableReads& get_table_reads,
                              const IGetAnswers& get_answers);
    const pns_conflict_set* find_nogood(const pns_path* path) const;

private:
    const IFindNogood& find_nogood_in_store_;
    const IGetTableReads& get_table_reads_;
    const IGetAnswers& get_answers_;
};

#define PNS_CURRENT_NOGOOD_FINDER_TEMPLATE \
    template<typename IFindNogood, typename IGetTableReads, typename IGetAnswers>
#define PNS_CURRENT_NOGOOD_FINDER pns_current_nogood_finder<IFindNogood, IGetTableReads, IGetAnswers>

PNS_CURRENT_NOGOOD_FINDER_TEMPLATE
PNS_CURRENT_NOGOOD_FINDER::pns_current_nogood_finder(const IFindNogood& find_nogood_in_store,
                                                     const IGetTableReads& get_table_reads,
                                                     const IGetAnswers& get_answers)
    : find_nogood_in_store_(find_nogood_in_store)
    , get_table_reads_(get_table_reads)
    , get_answers_(get_answers) {}

PNS_CURRENT_NOGOOD_FINDER_TEMPLATE
const pns_conflict_set* PNS_CURRENT_NOGOOD_FINDER::find_nogood(const pns_path* path) const {
    const pns_conflict_set* nogood = find_nogood_in_store_.find_nogood(path);
    if (nogood == nullptr)
        return nullptr;
    for (const pns_table_read& read : get_table_reads_.get_table_reads(path)) {
        const bool grown = get_answers_.get_answers(read.call).size() != read.answer_count;
        if (grown)
            return nullptr;
    }
    return nogood;
}

#undef PNS_CURRENT_NOGOOD_FINDER
#undef PNS_CURRENT_NOGOOD_FINDER_TEMPLATE

#endif
