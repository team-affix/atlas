#include "infrastructure/dbuct_pns_berkelium_command_handler.hpp"
#include "parser/hpp/import_database_from_file.hpp"
#include "parser/hpp/import_functions_from_file.hpp"
#include "parser/hpp/import_goals_from_string.hpp"
#include "parser/hpp/import_guides_from_file.hpp"
#include <iostream>

dbuct_pns_berkelium_command_handler::dbuct_pns_berkelium_command_handler(
    const std::string& file,
    const std::string& goals_str,
    size_t frontier_budget,
    uint32_t seed,
    double exploration_constant,
    double grant_k,
    pns_goal_chooser_weights goal_chooser_weights,
    const std::vector<std::string>& guide_paths,
    const std::vector<std::string>& function_paths,
    size_t sim_progress_interval)
    : var_names_()
    , print_var_()
    , functor_names_()
    , print_functor_(functor_names_)
    , parse_var_seq_(0)
    , functor_map_()
    , next_functor_id_(k_first_user_functor_id)
    , parse_pool_()
    , printer_()
    , database_()
    , initial_goals_()
    , var_name_to_idx_()
    , guides_()
    , functions_()
    , runtime_()
    , clock_()
    , solve_timer_(clock_)
    , print_bindings_()
    , print_progress_(solve_timer_)
    , is_tty_()
    , try_read_byte_()
    , idle_()
    , pause_poller_(print_progress_, is_tty_, try_read_byte_, idle_)
    , solve_loop_(print_bindings_, print_progress_, pause_poller_, print_progress_,
                  solve_timer_, solve_timer_, sim_progress_interval) {
    parse_pool_.emplace();
    printer_.emplace(std::cout, print_var_, print_functor_);

    import_database_from_file(
        file, parse_pool_.value(), parse_pool_.value(), database_, functor_map_, next_functor_id_);
    var_name_to_idx_ = import_goals_from_string(
        goals_str, parse_pool_.value(), parse_pool_.value(), parse_var_seq_, initial_goals_, functor_map_,
        next_functor_id_);
    for (const std::string& guide_path : guide_paths)
        import_guides_from_file(
            guide_path, parse_pool_.value(), parse_pool_.value(), guides_, functor_map_, next_functor_id_);
    for (const std::string& function_path : function_paths)
        import_functions_from_file(
            function_path, parse_pool_.value(), parse_pool_.value(), functions_, functor_map_, next_functor_id_);
    const uint32_t initial_frame_offset = parse_var_seq_.peek();
    for (const auto& [name, idx] : var_name_to_idx_)
        var_names_.set_name(idx, name);
    for (const auto& [name, id] : functor_map_)
        functor_names_.set_name(id, name);

    runtime_.emplace(
        database_, initial_goals_, initial_frame_offset, frontier_budget, seed, exploration_constant, grant_k,
        goal_chooser_weights, guides_, functions_);
    print_progress_.set_runtime(runtime_.value());
}

void dbuct_pns_berkelium_command_handler::operator()() {
    solve_loop_.run(runtime_.value(), printer_.value(), parse_pool_.value(), var_name_to_idx_);
}
