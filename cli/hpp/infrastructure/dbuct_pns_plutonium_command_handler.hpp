#ifndef DBUCT_PNS_PLUTONIUM_COMMAND_HANDLER_HPP
#define DBUCT_PNS_PLUTONIUM_COMMAND_HANDLER_HPP

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include "infrastructure/db.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/expr_printer.hpp"
#include "infrastructure/id_var_printer.hpp"
#include "infrastructure/named_functor_printer.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/non_backtracking_var_sequencer.hpp"
#include "infrastructure/dbuct_pns_plutonium_runtime.hpp"
#include "infrastructure/pause_poller.hpp"
#include "infrastructure/print_bindings.hpp"
#include "infrastructure/print_trim_progress.hpp"
#include "infrastructure/solve_loop.hpp"
#include "infrastructure/solve_timer.hpp"
#include "infrastructure/stdin_idle.hpp"
#include "infrastructure/stdin_is_tty.hpp"
#include "infrastructure/stdin_try_read_byte.hpp"
#include "infrastructure/steady_now.hpp"
#include "infrastructure/functor_names.hpp"
#include "infrastructure/var_names.hpp"

// CLI handler for the `dbuct-pns-plutonium` command: parses the database and goals, wires up a
// dbuct_pns_plutonium_runtime (Uranium's search over file-backed path and tree stores, paged out over a memory budget),
// and drives the shared solve loop that prints solutions and progress. Each progress line also says what trimming
// erased since the previous one.
struct dbuct_pns_plutonium_command_handler {
    using printer_t = expr_printer<id_var_printer, named_functor_printer<functor_names>>;
    using SolveTimer     = solve_timer<steady_now>;
    using PrintBindings  = print_bindings<dbuct_pns_plutonium_runtime, printer_t>;
    using PrintProgress  = print_trim_progress<dbuct_pns_plutonium_runtime, SolveTimer>;
    using PausePoller    = pause_poller<PrintProgress, stdin_is_tty, stdin_try_read_byte, stdin_idle>;
    using SolveLoop      = solve_loop<dbuct_pns_plutonium_runtime, printer_t, PrintBindings, PrintProgress,
                                      PausePoller, PrintProgress, SolveTimer, SolveTimer>;

    dbuct_pns_plutonium_command_handler(
        const std::string& file,
        const std::string& goals_str,
        size_t frontier_budget,
        uint32_t seed,
        double exploration_constant,
        double grant_k,
        size_t memory_budget_bytes,
        const std::string& cache_directory,
        size_t sim_progress_interval);

    void operator()();

private:
    var_names var_names_;
    id_var_printer print_var_;
    functor_names functor_names_;
    named_functor_printer<functor_names> print_functor_;
    non_backtracking_var_sequencer parse_var_seq_;
    std::map<std::string, uint32_t> functor_map_;
    uint32_t next_functor_id_;
    std::optional<expr_pool> parse_pool_;
    std::optional<printer_t> printer_;
    db database_;
    initial_goal_exprs initial_goals_;
    std::map<std::string, uint32_t> var_name_to_idx_;
    std::optional<dbuct_pns_plutonium_runtime> runtime_;
    steady_now clock_;
    SolveTimer solve_timer_;
    PrintBindings print_bindings_;
    PrintProgress print_progress_;
    stdin_is_tty is_tty_;
    stdin_try_read_byte try_read_byte_;
    stdin_idle idle_;
    PausePoller pause_poller_;
    SolveLoop solve_loop_;
};

#endif
