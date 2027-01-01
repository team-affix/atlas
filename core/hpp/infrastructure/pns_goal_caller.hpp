#ifndef PNS_GOAL_CALLER_HPP
#define PNS_GOAL_CALLER_HPP

#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_table_read.hpp"

// Turns a goal over to its table: opens the table of the goal's call, records how many answers the goal finds there,
// and eliminates the goal's rule candidates. The table was picked by the goal's bindings, so the goal and its call
// are recorded among the goal's clashes: explaining that pair reads every binding the call was made from.
template<typename IFindCall, typename IOpenTable, typename IGetAnswers, typename IRecordTableRead,
         typename ICountVars, typename IBumpFrameAllocator, typename IGetGoalExpr, typename IGetCurrentPath,
         typename IAddClash, typename IEliminateCandidates>
struct pns_goal_caller {
    pns_goal_caller(IFindCall& find_call,
                    IOpenTable& open_table,
                    const IGetAnswers& get_answers,
                    IRecordTableRead& record_table_read,
                    const ICountVars& count_vars,
                    IBumpFrameAllocator& bump_frame_allocator,
                    const IGetGoalExpr& get_goal_expr,
                    const IGetCurrentPath& get_current_path,
                    IAddClash& add_clash,
                    IEliminateCandidates& eliminate_candidates);
    void call_goal(const goal_lineage* gl);

private:
    IFindCall& find_call_;
    IOpenTable& open_table_;
    const IGetAnswers& get_answers_;
    IRecordTableRead& record_table_read_;
    const ICountVars& count_vars_;
    IBumpFrameAllocator& bump_frame_allocator_;
    const IGetGoalExpr& get_goal_expr_;
    const IGetCurrentPath& get_current_path_;
    IAddClash& add_clash_;
    IEliminateCandidates& eliminate_candidates_;
};

#define PNS_GOAL_CALLER_TEMPLATE \
    template<typename IFindCall, typename IOpenTable, typename IGetAnswers, typename IRecordTableRead, \
             typename ICountVars, typename IBumpFrameAllocator, typename IGetGoalExpr, typename IGetCurrentPath, \
             typename IAddClash, typename IEliminateCandidates>
#define PNS_GOAL_CALLER \
    pns_goal_caller<IFindCall, IOpenTable, IGetAnswers, IRecordTableRead, ICountVars, IBumpFrameAllocator, \
                    IGetGoalExpr, IGetCurrentPath, IAddClash, IEliminateCandidates>

PNS_GOAL_CALLER_TEMPLATE
PNS_GOAL_CALLER::pns_goal_caller(IFindCall& find_call,
                                 IOpenTable& open_table,
                                 const IGetAnswers& get_answers,
                                 IRecordTableRead& record_table_read,
                                 const ICountVars& count_vars,
                                 IBumpFrameAllocator& bump_frame_allocator,
                                 const IGetGoalExpr& get_goal_expr,
                                 const IGetCurrentPath& get_current_path,
                                 IAddClash& add_clash,
                                 IEliminateCandidates& eliminate_candidates)
    : find_call_(find_call)
    , open_table_(open_table)
    , get_answers_(get_answers)
    , record_table_read_(record_table_read)
    , count_vars_(count_vars)
    , bump_frame_allocator_(bump_frame_allocator)
    , get_goal_expr_(get_goal_expr)
    , get_current_path_(get_current_path)
    , add_clash_(add_clash)
    , eliminate_candidates_(eliminate_candidates) {}

PNS_GOAL_CALLER_TEMPLATE
void PNS_GOAL_CALLER::call_goal(const goal_lineage* gl) {
    const expr* call = find_call_.find_call(gl);
    open_table_.open_table(call);
    record_table_read_.record_table_read(
        gl, pns_table_read{.call = call, .answer_count = get_answers_.get_answers(call).size()});
    const uint32_t frame_offset = bump_frame_allocator_.bump(count_vars_.count_vars(call));
    add_clash_.add_clash(gl, pns_clash{
        .unification = {.goal = get_goal_expr_.get(gl), .head = framed_expr{call, frame_offset}},
        .node = get_current_path_.current()});
    eliminate_candidates_.eliminate_candidates(gl);
}

#undef PNS_GOAL_CALLER
#undef PNS_GOAL_CALLER_TEMPLATE

#endif
