#ifndef PNS_SWEEPING_OPTION_CHOOSER_HPP
#define PNS_SWEEPING_OPTION_CHOOSER_HPP

#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Chooses among the answers of a table without letting a stream of new ones starve the old. A chooser that tries
// every new option first would follow a growing table forever. So every other visit to a turn offers one option only,
// and those visits sweep over the options from the oldest on, each sweep one option longer than the last. An option
// left open is then offered again and again, however many follow it.
template<typename IGetCurrentPath, typename IGetVisitCount, typename IAddVisit, typename IChooseOption>
struct pns_sweeping_option_chooser {
    pns_sweeping_option_chooser(const IGetCurrentPath& get_current_path,
                                const IGetVisitCount& get_visit_count,
                                IAddVisit& add_visit,
                                IChooseOption& choose_option);
    const resolution_lineage* choose_option(const std::vector<const resolution_lineage*>& options);

private:
    const IGetCurrentPath& get_current_path_;
    const IGetVisitCount& get_visit_count_;
    IAddVisit& add_visit_;
    IChooseOption& choose_option_;
};

#define PNS_SWEEPING_OPTION_CHOOSER_TEMPLATE \
    template<typename IGetCurrentPath, typename IGetVisitCount, typename IAddVisit, typename IChooseOption>
#define PNS_SWEEPING_OPTION_CHOOSER \
    pns_sweeping_option_chooser<IGetCurrentPath, IGetVisitCount, IAddVisit, IChooseOption>

PNS_SWEEPING_OPTION_CHOOSER_TEMPLATE
PNS_SWEEPING_OPTION_CHOOSER::pns_sweeping_option_chooser(const IGetCurrentPath& get_current_path,
                                                         const IGetVisitCount& get_visit_count,
                                                         IAddVisit& add_visit,
                                                         IChooseOption& choose_option)
    : get_current_path_(get_current_path)
    , get_visit_count_(get_visit_count)
    , add_visit_(add_visit)
    , choose_option_(choose_option) {}

PNS_SWEEPING_OPTION_CHOOSER_TEMPLATE
const resolution_lineage* PNS_SWEEPING_OPTION_CHOOSER::choose_option(
    const std::vector<const resolution_lineage*>& options) {
    const pns_path* path = get_current_path_.current();
    const size_t visit_count = get_visit_count_.get_visit_count(path);
    add_visit_.add_visit(path);
    const bool offer_all = (visit_count % 2) == 0;
    if (offer_all)
        return choose_option_.choose_option(options);
    size_t sweep_position = visit_count / 2;
    size_t sweep_length = 1;
    while (sweep_position >= sweep_length) {
        sweep_position -= sweep_length;
        ++sweep_length;
    }
    return choose_option_.choose_option({options[sweep_position % options.size()]});
}

#undef PNS_SWEEPING_OPTION_CHOOSER
#undef PNS_SWEEPING_OPTION_CHOOSER_TEMPLATE

#endif
