#ifndef PNS_ANSWER_RECORDING_EPISODE_RUNNER_HPP
#define PNS_ANSWER_RECORDING_EPISODE_RUNNER_HPP

#include "value_objects/sim_termination.hpp"

// Runs an episode and, if it solved a table's task rather than the query, records the answer it found.
template<typename IRunEpisode, typename IIsQuerySolution, typename IRecordAnswer>
struct pns_answer_recording_episode_runner {
    pns_answer_recording_episode_runner(IRunEpisode& run_episode,
                                        const IIsQuerySolution& is_query_solution,
                                        IRecordAnswer& record_answer);
    sim_termination run();

private:
    IRunEpisode& run_episode_;
    const IIsQuerySolution& is_query_solution_;
    IRecordAnswer& record_answer_;
};

#define PNS_ANSWER_RECORDING_EPISODE_RUNNER_TEMPLATE \
    template<typename IRunEpisode, typename IIsQuerySolution, typename IRecordAnswer>
#define PNS_ANSWER_RECORDING_EPISODE_RUNNER \
    pns_answer_recording_episode_runner<IRunEpisode, IIsQuerySolution, IRecordAnswer>

PNS_ANSWER_RECORDING_EPISODE_RUNNER_TEMPLATE
PNS_ANSWER_RECORDING_EPISODE_RUNNER::pns_answer_recording_episode_runner(
    IRunEpisode& run_episode,
    const IIsQuerySolution& is_query_solution,
    IRecordAnswer& record_answer)
    : run_episode_(run_episode)
    , is_query_solution_(is_query_solution)
    , record_answer_(record_answer) {}

PNS_ANSWER_RECORDING_EPISODE_RUNNER_TEMPLATE
sim_termination PNS_ANSWER_RECORDING_EPISODE_RUNNER::run() {
    const sim_termination termination = run_episode_.run();
    if (termination != sim_termination::solved)
        return termination;
    if (!is_query_solution_.is_query_solution())
        record_answer_.record_answer();
    return termination;
}

#undef PNS_ANSWER_RECORDING_EPISODE_RUNNER
#undef PNS_ANSWER_RECORDING_EPISODE_RUNNER_TEMPLATE

#endif
