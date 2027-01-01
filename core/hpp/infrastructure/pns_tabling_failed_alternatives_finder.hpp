#ifndef PNS_TABLING_FAILED_ALTERNATIVES_FINDER_HPP
#define PNS_TABLING_FAILED_ALTERNATIVES_FINDER_HPP

#include <optional>
#include <utility>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// For a decision just learned to fail, finds whether every other option it had has failed too. If so, returns the
// union of their conflict sets, less each option's own node; if any option is still open, returns nothing. The
// decision itself counts as open again if a table its failure was read from has grown since. The options of a called
// goal include the answers its table did not hold: they are open if the table has grown since the goal read it. The
// root goal's options are the search's tasks, and it has failed once the query is complete, whatever other tasks are
// still open.
template<typename IFindNogood, typename IIsQueryComplete, typename IFindTableRead, typename IGetAnswers,
         typename IFindTurn, typename IFindPath>
struct pns_tabling_failed_alternatives_finder {
    pns_tabling_failed_alternatives_finder(IFindNogood& find_nogood,
                                           const IIsQueryComplete& is_query_complete,
                                           const IFindTableRead& find_table_read,
                                           const IGetAnswers& get_answers,
                                           const IFindTurn& find_turn,
                                           const IFindPath& find_path);
    std::optional<pns_conflict_set> find_failed_alternatives(const pns_path* decision);

private:
    IFindNogood& find_nogood_;
    const IIsQueryComplete& is_query_complete_;
    const IFindTableRead& find_table_read_;
    const IGetAnswers& get_answers_;
    const IFindTurn& find_turn_;
    const IFindPath& find_path_;
};

#define PNS_TABLING_FAILED_ALTERNATIVES_FINDER_TEMPLATE \
    template<typename IFindNogood, typename IIsQueryComplete, typename IFindTableRead, typename IGetAnswers, \
             typename IFindTurn, typename IFindPath>
#define PNS_TABLING_FAILED_ALTERNATIVES_FINDER \
    pns_tabling_failed_alternatives_finder<IFindNogood, IIsQueryComplete, IFindTableRead, IGetAnswers, IFindTurn, \
                                           IFindPath>

PNS_TABLING_FAILED_ALTERNATIVES_FINDER_TEMPLATE
PNS_TABLING_FAILED_ALTERNATIVES_FINDER::pns_tabling_failed_alternatives_finder(
    IFindNogood& find_nogood,
    const IIsQueryComplete& is_query_complete,
    const IFindTableRead& find_table_read,
    const IGetAnswers& get_answers,
    const IFindTurn& find_turn,
    const IFindPath& find_path)
    : find_nogood_(find_nogood)
    , is_query_complete_(is_query_complete)
    , find_table_read_(find_table_read)
    , get_answers_(get_answers)
    , find_turn_(find_turn)
    , find_path_(find_path) {}

PNS_TABLING_FAILED_ALTERNATIVES_FINDER_TEMPLATE
std::optional<pns_conflict_set> PNS_TABLING_FAILED_ALTERNATIVES_FINDER::find_failed_alternatives(
    const pns_path* decision) {
    if (find_nogood_.find_nogood(decision) == nullptr)
        return std::nullopt;
    const goal_lineage* gl = decision->resolution->parent;
    std::vector<const pns_path*> merged;
    const bool root_goal = gl->parent == nullptr;
    if (root_goal) {
        if (!is_query_complete_.is_complete(gl))
            return std::nullopt;
        return pns_conflict_set::of(std::move(merged));
    }
    const pns_table_read* read = find_table_read_.find_table_read(gl);
    if (read != nullptr && get_answers_.get_answers(read->call).size() != read->answer_count)
        return std::nullopt;
    const pns_turn_record* turn = find_turn_.find_turn(decision);
    DEBUG_ASSERT(turn != nullptr);
    for (const resolution_lineage* option : turn->options) {
        if (option == decision->resolution || option->idx == k_awaited_rule_id)
            continue;
        const pns_path* alternative = find_path_.find_path(decision->parent, option);
        if (alternative == nullptr)
            return std::nullopt;
        const pns_conflict_set* failed = find_nogood_.find_nogood(alternative);
        if (failed == nullptr)
            return std::nullopt;
        for (const pns_path* blamed : failed->decisions) {
            if (blamed == alternative)
                continue;
            merged.push_back(blamed);
        }
    }
    return pns_conflict_set::of(std::move(merged));
}

#undef PNS_TABLING_FAILED_ALTERNATIVES_FINDER
#undef PNS_TABLING_FAILED_ALTERNATIVES_FINDER_TEMPLATE

#endif
