#ifndef PNS_ANSWER_OPTIONS_FINDER_HPP
#define PNS_ANSWER_OPTIONS_FINDER_HPP

#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

// Finds a called goal's options: the answers it found in its table, less those whose child path is a nogood. Each of
// those is recorded as a nogood elimination of the goal.
template<typename IFindTableRead, typename IGetAnswers, typename IFindResolutionLineage,
         typename IMakeResolutionLineage, typename IGetCurrentPath, typename IFindPath, typename IFindNogood,
         typename IAddNogoodElimination>
struct pns_answer_options_finder {
    pns_answer_options_finder(const IFindTableRead& find_table_read,
                              const IGetAnswers& get_answers,
                              const IFindResolutionLineage& find_resolution_lineage,
                              IMakeResolutionLineage& make_resolution_lineage,
                              const IGetCurrentPath& get_current_path,
                              const IFindPath& find_path,
                              const IFindNogood& find_nogood,
                              IAddNogoodElimination& add_nogood_elimination);
    std::vector<const resolution_lineage*> find_options(const goal_lineage* gl);

private:
    const IFindTableRead& find_table_read_;
    const IGetAnswers& get_answers_;
    const IFindResolutionLineage& find_resolution_lineage_;
    IMakeResolutionLineage& make_resolution_lineage_;
    const IGetCurrentPath& get_current_path_;
    const IFindPath& find_path_;
    const IFindNogood& find_nogood_;
    IAddNogoodElimination& add_nogood_elimination_;
};

#define PNS_ANSWER_OPTIONS_FINDER_TEMPLATE \
    template<typename IFindTableRead, typename IGetAnswers, typename IFindResolutionLineage, \
             typename IMakeResolutionLineage, typename IGetCurrentPath, typename IFindPath, typename IFindNogood, \
             typename IAddNogoodElimination>
#define PNS_ANSWER_OPTIONS_FINDER \
    pns_answer_options_finder<IFindTableRead, IGetAnswers, IFindResolutionLineage, IMakeResolutionLineage, \
                              IGetCurrentPath, IFindPath, IFindNogood, IAddNogoodElimination>

PNS_ANSWER_OPTIONS_FINDER_TEMPLATE
PNS_ANSWER_OPTIONS_FINDER::pns_answer_options_finder(const IFindTableRead& find_table_read,
                                                     const IGetAnswers& get_answers,
                                                     const IFindResolutionLineage& find_resolution_lineage,
                                                     IMakeResolutionLineage& make_resolution_lineage,
                                                     const IGetCurrentPath& get_current_path,
                                                     const IFindPath& find_path,
                                                     const IFindNogood& find_nogood,
                                                     IAddNogoodElimination& add_nogood_elimination)
    : find_table_read_(find_table_read)
    , get_answers_(get_answers)
    , find_resolution_lineage_(find_resolution_lineage)
    , make_resolution_lineage_(make_resolution_lineage)
    , get_current_path_(get_current_path)
    , find_path_(find_path)
    , find_nogood_(find_nogood)
    , add_nogood_elimination_(add_nogood_elimination) {}

PNS_ANSWER_OPTIONS_FINDER_TEMPLATE
std::vector<const resolution_lineage*> PNS_ANSWER_OPTIONS_FINDER::find_options(const goal_lineage* gl) {
    const std::vector<rule_id>& answers = get_answers_.get_answers(find_table_read_.find_table_read(gl)->call);
    const pns_path* current = get_current_path_.current();
    std::vector<const resolution_lineage*> options;
    for (const rule_id answer : answers) {
        const resolution_lineage* made = find_resolution_lineage_.find_resolution_lineage(gl, answer);
        const pns_path* child = made == nullptr ? nullptr : find_path_.find_path(current, made);
        const bool failed = child != nullptr && find_nogood_.find_nogood(child) != nullptr;
        if (failed) {
            add_nogood_elimination_.add_nogood_elimination(gl, child);
            continue;
        }
        options.push_back(make_resolution_lineage_.make_resolution_lineage(gl, answer));
    }
    return options;
}

#undef PNS_ANSWER_OPTIONS_FINDER
#undef PNS_ANSWER_OPTIONS_FINDER_TEMPLATE

#endif
