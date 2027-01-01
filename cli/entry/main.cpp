#include <CLI/CLI.hpp>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>
#include "value_objects/pud_module_id.hpp"
#include "infrastructure/basic_command_handler.hpp"
#include "infrastructure/dbuct_genius_command_handler.hpp"
#include "infrastructure/dbuct_genius_fc_command_handler.hpp"
#include "infrastructure/dbuct_horizon_command_handler.hpp"
#include "infrastructure/dbuct_horizon_fc_command_handler.hpp"
#include "infrastructure/dbuct_quell_command_handler.hpp"
#include "infrastructure/dbuct_quell_fc_command_handler.hpp"
#include "infrastructure/dbuct_pns_berkelium_command_handler.hpp"
#include "infrastructure/dbuct_pns_curium_command_handler.hpp"
#include "infrastructure/dbuct_pns_gallium_command_handler.hpp"
#include "infrastructure/dbuct_pns_uranium_command_handler.hpp"
#include "infrastructure/dbuct_pns_plutonium_command_handler.hpp"
#include "infrastructure/dbuct_ridge_command_handler.hpp"
#include "infrastructure/dbuct_ridge_bt_command_handler.hpp"
#include "infrastructure/dbuct_ridge_fc_command_handler.hpp"
#include "infrastructure/dbuct_ridge_fgt_command_handler.hpp"
#include "infrastructure/genius_command_handler.hpp"
#include "infrastructure/genius_fc_command_handler.hpp"
#include "infrastructure/horizon_command_handler.hpp"
#include "infrastructure/horizon_fc_command_handler.hpp"
#include "infrastructure/quell_command_handler.hpp"
#include "infrastructure/quell_fc_command_handler.hpp"
#include "infrastructure/ridge_fgt_command_handler.hpp"
#include "infrastructure/ridge_command_handler.hpp"
#include "infrastructure/phoenix_command_handler.hpp"
#include "infrastructure/phoenix_fc_command_handler.hpp"
#include "infrastructure/dbuct_phoenix_command_handler.hpp"
#include "infrastructure/dbuct_phoenix_fc_command_handler.hpp"
#include "infrastructure/ridge_bt_command_handler.hpp"
#include "infrastructure/ridge_bt_fgt_command_handler.hpp"
#include "infrastructure/ridge_fc_command_handler.hpp"
#include "infrastructure/pud_module_create_command_handler.hpp"
#include "infrastructure/pud_module_inspect_command_handler.hpp"
#include "infrastructure/pud_module_page_command_handler.hpp"
#include "infrastructure/pud_module_unpage_command_handler.hpp"
#include "infrastructure/burrow_command_handler.hpp"
#include "infrastructure/cairn_command_handler.hpp"
#include "infrastructure/forager_command_handler.hpp"
#include "infrastructure/lodestar_command_handler.hpp"
#include "infrastructure/hex_uint64.hpp"

#ifndef ATLAS_GIT_TAG
#define ATLAS_GIT_TAG "unknown"
#endif

int main(int argc, char** argv) {
    CLI::App app{"Atlas CHC Solver"};
    app.name("atlas");
    app.set_version_flag("-v,--version", ATLAS_GIT_TAG);
    app.require_subcommand(1);

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        size_t sim_progress_interval = 1000;
    } basic_opts;

    auto* basic_sub = app.add_subcommand("basic", "Run the basic solver (random decisions + joint elimination)");
    basic_sub->add_option("file", basic_opts.file, "CHC input file")->required();
    basic_sub->add_option("-g,--goal", basic_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    basic_sub->add_option("--max-resolutions", basic_opts.max_resolutions, "Max resolutions");
    basic_sub->add_option("--seed", basic_opts.seed, "RNG seed");
    basic_sub->add_option("--sim-progress-interval", basic_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    basic_sub->callback([&]() {
        basic_command_handler h(basic_opts.file, basic_opts.goals_str,
                                basic_opts.max_resolutions, basic_opts.seed,
                                basic_opts.sim_progress_interval);
        h();
    });

    auto* module_app = app.add_subcommand("module", "PUD module files");
    module_app->require_subcommand(1);

    struct {
        std::string database_path;
        std::string output_path;
        std::vector<std::string> dependency_hex;
    } module_create_opts;

    auto* module_create_sub = module_app->add_subcommand(
        "create",
        "Create a binary PUD module file from a CHC database");
    module_create_sub->add_option("--db", module_create_opts.database_path, "CHC input file")->required();
    module_create_sub->add_option("-o,--output", module_create_opts.output_path, "Output module file")->required();
    module_create_sub->add_option(
        "--deps",
        module_create_opts.dependency_hex,
        "Direct dependency module IDs (hex, repeatable)");
    module_create_sub->callback([&]() {
        hex_uint64 hex_codec;
        std::vector<pud_module_id> dependencies;
        dependencies.reserve(module_create_opts.dependency_hex.size());
        for (const std::string& hex : module_create_opts.dependency_hex)
            dependencies.push_back(hex_codec.parse_hex(hex));
        pud_module_create_command_handler handler{
            module_create_opts.database_path,
            std::move(dependencies),
            module_create_opts.output_path};
        handler();
    });

    struct {
        std::string input_path;
        std::string output_directory;
    } module_page_opts;

    auto* module_page_sub = module_app->add_subcommand(
        "page", "Write a binary PUD module file out as a paged module directory, for Burrow");
    module_page_sub->add_option("module", module_page_opts.input_path, "Binary PUD module file")->required();
    module_page_sub->add_option("-o,--output", module_page_opts.output_directory, "New paged module directory")
        ->required();
    module_page_sub->callback([&]() {
        pud_module_page_command_handler handler{module_page_opts.input_path, module_page_opts.output_directory};
        handler();
    });

    struct {
        std::string input_directory;
        std::string output_path;
    } module_unpage_opts;

    auto* module_unpage_sub = module_app->add_subcommand(
        "unpage", "Write a paged module directory back out as a binary PUD module file");
    module_unpage_sub->add_option("module", module_unpage_opts.input_directory, "Paged module directory")->required();
    module_unpage_sub->add_option("-o,--output", module_unpage_opts.output_path, "Binary module file to write")
        ->required();
    module_unpage_sub->callback([&]() {
        pud_module_unpage_command_handler handler{module_unpage_opts.input_directory, module_unpage_opts.output_path};
        handler();
    });

    struct {
        std::string input_path;
        bool id_only = false;
        bool deps_only = false;
        bool detailed = false;
        bool show_inferences = false;
    } module_inspect_opts;

    auto* module_inspect_sub = module_app->add_subcommand(
        "inspect",
        "Print metadata from a binary PUD module file or a paged module directory");
    module_inspect_sub->add_option("module", module_inspect_opts.input_path, "Binary PUD module file")->required();
    auto* module_inspect_id_flag = module_inspect_sub->add_flag(
        "--id",
        module_inspect_opts.id_only,
        "Print only the module id (hex, one line)");
    auto* module_inspect_deps_flag = module_inspect_sub->add_flag(
        "--deps",
        module_inspect_opts.deps_only,
        "Print only dependencies (hex, space-separated on one line)");
    module_inspect_id_flag->excludes(module_inspect_deps_flag);
    auto* module_inspect_detailed_flag = module_inspect_sub->add_flag(
        "--detailed",
        module_inspect_opts.detailed,
        "After the summary, print each axiom node id and its stored clause");
    module_inspect_detailed_flag->excludes(module_inspect_id_flag);
    module_inspect_detailed_flag->excludes(module_inspect_deps_flag);
    auto* module_inspect_inferences_flag = module_inspect_sub->add_flag(
        "--show-inferences",
        module_inspect_opts.show_inferences,
        "With --detailed, also print each inference node (parent and call site)");
    module_inspect_inferences_flag->needs(module_inspect_detailed_flag);
    module_inspect_sub->callback([&]() {
        pud_module_inspect_command_handler handler{
            module_inspect_opts.input_path,
            module_inspect_opts.id_only,
            module_inspect_opts.deps_only,
            module_inspect_opts.detailed,
            module_inspect_opts.show_inferences};
        handler();
    });

    struct {
        std::vector<std::string> modules;
        std::string focus;
        size_t max_unfolds = 1000;
        size_t ratio = 10;
        size_t max_node_depth = 64;
        size_t max_open_goals = std::numeric_limits<size_t>::max();
        size_t sim_progress_interval = 1000;
        size_t save_every = 0;
        bool report_stored_solutions = false;
        bool quiet = false;
    } lodestar_opts;

    auto* lodestar_sub = app.add_subcommand("lodestar", "Run the Lodestar PUD solver");
    lodestar_sub->add_option("modules", lodestar_opts.modules, "PUD module files")->required()->expected(1, -1);
    lodestar_sub->add_option("--focus", lodestar_opts.focus, "Conjecture node, <module-hex>:<node>")->required();
    lodestar_sub->add_option(
        "--max-unfolds", lodestar_opts.max_unfolds, "Max unfolds this run; when spent the run ends without a final line");
    lodestar_sub->add_option("--ratio", lodestar_opts.ratio, "Non-conjecture unfolds per conjecture unfold");
    lodestar_sub->add_option("--max-node-depth", lodestar_opts.max_node_depth, "Max inference depth of a node");
    lodestar_sub->add_option(
        "--max-open-goals", lodestar_opts.max_open_goals, "Max open goals of a node that may be unfolded (default: no limit)");
    lodestar_sub->add_option("--sim-progress-interval", lodestar_opts.sim_progress_interval,
                             "Print progress every N unfolds (0 disables)");
    lodestar_sub->add_option(
        "--save-every",
        lodestar_opts.save_every,
        "Overwrite each module file with its current state every N unfolds and when the run ends "
        "(0, the default, never writes)");
    lodestar_sub->add_flag(
        "--report-stored-solutions",
        lodestar_opts.report_stored_solutions,
        "Also report solutions an earlier run already derived and saved in the modules");
    lodestar_sub->add_flag(
        "-q,--quiet",
        lodestar_opts.quiet,
        "Do not print runtime initialization and module loading; progress lines still follow --sim-progress-interval");
    lodestar_sub->callback([&]() {
        lodestar_command_handler handler{
            lodestar_opts.modules,
            lodestar_opts.focus,
            lodestar_opts.max_unfolds,
            lodestar_opts.ratio,
            lodestar_opts.max_node_depth,
            lodestar_opts.max_open_goals,
            lodestar_opts.sim_progress_interval,
            lodestar_opts.save_every,
            lodestar_opts.report_stored_solutions,
            lodestar_opts.quiet};
        handler();
    });

    struct {
        std::vector<std::string> modules;
        std::string focus;
        size_t max_unfolds = 1000;
        size_t cascade_depth = 1;
        size_t max_node_depth = 64;
        size_t max_open_goals = std::numeric_limits<size_t>::max();
        size_t sim_progress_interval = 1000;
        size_t save_every = 0;
        bool report_stored_solutions = false;
        bool quiet = false;
    } forager_opts;

    auto* forager_sub = app.add_subcommand("forager", "Run the Forager PUD solver");
    forager_sub->add_option("modules", forager_opts.modules, "PUD module files")->required()->expected(1, -1);
    forager_sub->add_option("--focus", forager_opts.focus, "Conjecture node, <module-hex>:<node>")->required();
    forager_sub->add_option(
        "--max-unfolds", forager_opts.max_unfolds, "Max unfolds this run; when spent the run ends without a final line");
    forager_sub->add_option(
        "--cascade-depth",
        forager_opts.cascade_depth,
        "Witness levels unfolded after each focus unfold (0 unfolds focus leaves only)");
    forager_sub->add_option("--max-node-depth", forager_opts.max_node_depth, "Max inference depth of a node");
    forager_sub->add_option(
        "--max-open-goals", forager_opts.max_open_goals, "Max open goals of a node that may be unfolded (default: no limit)");
    forager_sub->add_option("--sim-progress-interval", forager_opts.sim_progress_interval,
                            "Print progress every N unfolds (0 disables)");
    forager_sub->add_option(
        "--save-every",
        forager_opts.save_every,
        "Overwrite each module file with its current state every N unfolds and when the run ends "
        "(0, the default, never writes)");
    forager_sub->add_flag(
        "--report-stored-solutions",
        forager_opts.report_stored_solutions,
        "Also report solutions an earlier run already derived and saved in the modules");
    forager_sub->add_flag(
        "-q,--quiet",
        forager_opts.quiet,
        "Do not print runtime initialization and module loading; progress lines still follow --sim-progress-interval");
    forager_sub->callback([&]() {
        forager_command_handler handler{
            forager_opts.modules,
            forager_opts.focus,
            forager_opts.max_unfolds,
            forager_opts.cascade_depth,
            forager_opts.max_node_depth,
            forager_opts.max_open_goals,
            forager_opts.sim_progress_interval,
            forager_opts.save_every,
            forager_opts.report_stored_solutions,
            forager_opts.quiet};
        handler();
    });

    struct {
        std::vector<std::string> modules;
        std::string focus;
        size_t max_unfolds = 1000;
        size_t cascade_depth = 1;
        size_t max_node_depth = 64;
        size_t max_open_goals = std::numeric_limits<size_t>::max();
        size_t sim_progress_interval = 1000;
        size_t save_every = 0;
        bool report_stored_solutions = false;
        bool quiet = false;
    } cairn_opts;

    auto* cairn_sub = app.add_subcommand("cairn", "Run the Cairn PUD solver");
    cairn_sub->add_option("modules", cairn_opts.modules, "PUD module files")->required()->expected(1, -1);
    cairn_sub->add_option("--focus", cairn_opts.focus, "Conjecture node, <module-hex>:<node>")->required();
    cairn_sub->add_option(
        "--max-unfolds", cairn_opts.max_unfolds, "Max unfolds this run; when spent the run ends without a final line");
    cairn_sub->add_option(
        "--cascade-depth",
        cairn_opts.cascade_depth,
        "Witness levels unfolded after each focus unfold (0 unfolds focus leaves only)");
    cairn_sub->add_option("--max-node-depth", cairn_opts.max_node_depth, "Max inference depth of a node");
    cairn_sub->add_option(
        "--max-open-goals", cairn_opts.max_open_goals, "Max open goals of a node that may be unfolded (default: no limit)");
    cairn_sub->add_option("--sim-progress-interval", cairn_opts.sim_progress_interval,
                            "Print progress every N unfolds (0 disables)");
    cairn_sub->add_option(
        "--save-every",
        cairn_opts.save_every,
        "Overwrite each module file with its current state every N unfolds and when the run ends "
        "(0, the default, never writes)");
    cairn_sub->add_flag(
        "--report-stored-solutions",
        cairn_opts.report_stored_solutions,
        "Also report solutions an earlier run already derived and saved in the modules");
    cairn_sub->add_flag(
        "-q,--quiet",
        cairn_opts.quiet,
        "Do not print runtime initialization and module loading; progress lines still follow --sim-progress-interval");
    cairn_sub->callback([&]() {
        cairn_command_handler handler{
            cairn_opts.modules,
            cairn_opts.focus,
            cairn_opts.max_unfolds,
            cairn_opts.cascade_depth,
            cairn_opts.max_node_depth,
            cairn_opts.max_open_goals,
            cairn_opts.sim_progress_interval,
            cairn_opts.save_every,
            cairn_opts.report_stored_solutions,
            cairn_opts.quiet};
        handler();
    });

    struct {
        std::vector<std::string> modules;
        std::string focus;
        size_t max_unfolds = 1000;
        size_t cascade_depth = 1;
        size_t max_node_depth = 64;
        size_t max_open_goals = std::numeric_limits<size_t>::max();
        size_t state_cache_mb = 1024;
        size_t node_cache_mb = 256;
        size_t max_disk_gb = 100;
        size_t sim_progress_interval = 1000;
        size_t save_every = 0;
        bool report_stored_solutions = false;
        bool quiet = false;
    } burrow_opts;

    auto* burrow_sub = app.add_subcommand("burrow", "Run the Burrow PUD solver over paged module directories");
    burrow_sub->add_option("modules", burrow_opts.modules, "Paged module directories (atlas module page)")
        ->required()
        ->expected(1, -1);
    burrow_sub->add_option("--focus", burrow_opts.focus, "Conjecture node, <module-hex>:<node>")->required();
    burrow_sub->add_option(
        "--max-unfolds", burrow_opts.max_unfolds, "Max unfolds this run; when spent the run ends without a final line");
    burrow_sub->add_option(
        "--cascade-depth",
        burrow_opts.cascade_depth,
        "Witness levels unfolded after each focus unfold (0 unfolds focus leaves only)");
    burrow_sub->add_option("--max-node-depth", burrow_opts.max_node_depth, "Max inference depth of a node");
    burrow_sub->add_option(
        "--max-open-goals", burrow_opts.max_open_goals, "Max open goals of a node that may be unfolded (default: no limit)");
    burrow_sub->add_option(
        "--state-cache-mb", burrow_opts.state_cache_mb, "Memory for node states worked out from their paths");
    burrow_sub->add_option(
        "--node-cache-mb", burrow_opts.node_cache_mb, "Memory per module for nodes decoded from its files");
    burrow_sub->add_option(
        "--max-disk-gb", burrow_opts.max_disk_gb, "Stop with DISK FULL once the modules' files take this much");
    burrow_sub->add_option("--sim-progress-interval", burrow_opts.sim_progress_interval,
                           "Print progress every N unfolds (0 disables)");
    burrow_sub->add_option(
        "--save-every",
        burrow_opts.save_every,
        "Flush the module files to disk every N unfolds and when the run ends (0, the default, flushes only at the "
        "end)");
    burrow_sub->add_flag(
        "--report-stored-solutions",
        burrow_opts.report_stored_solutions,
        "Also report solutions an earlier run already derived and saved in the modules");
    burrow_sub->add_flag(
        "-q,--quiet",
        burrow_opts.quiet,
        "Do not print runtime initialization, module opening or cache totals");
    burrow_sub->callback([&]() {
        constexpr size_t megabyte = size_t{1} << 20;
        burrow_command_handler handler{
            burrow_opts.modules,
            burrow_opts.focus,
            burrow_opts.max_unfolds,
            burrow_opts.cascade_depth,
            burrow_opts.max_node_depth,
            burrow_opts.max_open_goals,
            burrow_opts.state_cache_mb * megabyte,
            burrow_opts.node_cache_mb * megabyte,
            burrow_opts.max_disk_gb * 1024 * megabyte,
            burrow_opts.sim_progress_interval,
            burrow_opts.save_every,
            burrow_opts.report_stored_solutions,
            burrow_opts.quiet};
        handler();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
    } ridge_opts;

    auto* ridge_sub = app.add_subcommand("ridge", "Run the ridge solver (MCTS decisions + joint elimination)");
    ridge_sub->add_option("file", ridge_opts.file, "CHC input file")->required();
    ridge_sub->add_option("-g,--goal", ridge_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    ridge_sub->add_option("--max-resolutions", ridge_opts.max_resolutions, "Max resolutions");
    ridge_sub->add_option("--seed", ridge_opts.seed, "RNG seed");
    ridge_sub->add_option("--exploration-constant", ridge_opts.exploration_constant, "MCTS exploration constant");
    ridge_sub->add_option("--sim-progress-interval", ridge_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    ridge_sub->callback([&]() {
        ridge_command_handler h(ridge_opts.file, ridge_opts.goals_str,
                                ridge_opts.max_resolutions, ridge_opts.seed,
                                ridge_opts.exploration_constant,
                                ridge_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
    } phoenix_opts;

    auto* phoenix_sub = app.add_subcommand(
        "phoenix",
        "Run the phoenix solver (ridge reward + UCB1 goal choices, uniform random rule choices)");
    phoenix_sub->add_option("file", phoenix_opts.file, "CHC input file")->required();
    phoenix_sub->add_option("-g,--goal", phoenix_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    phoenix_sub->add_option("--max-resolutions", phoenix_opts.max_resolutions, "Max resolutions");
    phoenix_sub->add_option("--seed", phoenix_opts.seed, "RNG seed");
    phoenix_sub->add_option("--exploration-constant", phoenix_opts.exploration_constant,
                          "MCTS exploration constant for goal selection");
    phoenix_sub->add_option("--sim-progress-interval", phoenix_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    phoenix_sub->callback([&]() {
        phoenix_command_handler h(phoenix_opts.file, phoenix_opts.goals_str,
                                  phoenix_opts.max_resolutions, phoenix_opts.seed,
                                  phoenix_opts.exploration_constant,
                                  phoenix_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
    } phoenix_fc_opts;

    auto* phoenix_fc_sub = app.add_subcommand(
        "phoenix-fc",
        "Run the phoenix solver with fewer-candidate rollout (UCB1 goal choices, uniform random rule choices)");
    phoenix_fc_sub->add_option("file", phoenix_fc_opts.file, "CHC input file")->required();
    phoenix_fc_sub->add_option("-g,--goal", phoenix_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    phoenix_fc_sub->add_option("--max-resolutions", phoenix_fc_opts.max_resolutions, "Max resolutions");
    phoenix_fc_sub->add_option("--seed", phoenix_fc_opts.seed, "RNG seed");
    phoenix_fc_sub->add_option("--exploration-constant", phoenix_fc_opts.exploration_constant,
                          "MCTS exploration constant for goal selection");
    phoenix_fc_sub->add_option("--sim-progress-interval", phoenix_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    phoenix_fc_sub->callback([&]() {
        phoenix_fc_command_handler h(phoenix_fc_opts.file, phoenix_fc_opts.goals_str,
                                     phoenix_fc_opts.max_resolutions, phoenix_fc_opts.seed,
                                     phoenix_fc_opts.exploration_constant,
                                     phoenix_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
        size_t max_clauses           = 10000;
    } ridge_fgt_opts;

    auto* ridge_fgt_sub = app.add_subcommand(
        "ridge-fgt",
        "Run the ridge solver with forgetting CDCL (evicts least-recently-fired clauses when over --max-clauses)");
    ridge_fgt_sub->add_option("file", ridge_fgt_opts.file, "CHC input file")->required();
    ridge_fgt_sub->add_option("-g,--goal", ridge_fgt_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    ridge_fgt_sub->add_option("--max-resolutions", ridge_fgt_opts.max_resolutions, "Max resolutions");
    ridge_fgt_sub->add_option("--seed", ridge_fgt_opts.seed, "RNG seed");
    ridge_fgt_sub->add_option("--exploration-constant", ridge_fgt_opts.exploration_constant, "MCTS exploration constant");
    ridge_fgt_sub->add_option("--sim-progress-interval", ridge_fgt_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    ridge_fgt_sub->add_option("--max-clauses", ridge_fgt_opts.max_clauses,
                          "Max live CDCL clauses; least-recently-fired are evicted when over limit");
    ridge_fgt_sub->callback([&]() {
        ridge_fgt_command_handler h(ridge_fgt_opts.file, ridge_fgt_opts.goals_str,
                                    ridge_fgt_opts.max_resolutions, ridge_fgt_opts.seed,
                                    ridge_fgt_opts.exploration_constant,
                                    ridge_fgt_opts.sim_progress_interval,
                                    ridge_fgt_opts.max_clauses);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
    } ridge_bt_opts;

    auto* ridge_bt_sub = app.add_subcommand(
        "ridge-bt",
        "Run the ridge solver with binary-tree CDCL");
    ridge_bt_sub->add_option("file", ridge_bt_opts.file, "CHC input file")->required();
    ridge_bt_sub->add_option("-g,--goal", ridge_bt_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    ridge_bt_sub->add_option("--max-resolutions", ridge_bt_opts.max_resolutions, "Max resolutions");
    ridge_bt_sub->add_option("--seed", ridge_bt_opts.seed, "RNG seed");
    ridge_bt_sub->add_option("--exploration-constant", ridge_bt_opts.exploration_constant, "MCTS exploration constant");
    ridge_bt_sub->add_option("--sim-progress-interval", ridge_bt_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    ridge_bt_sub->callback([&]() {
        ridge_bt_command_handler h(ridge_bt_opts.file, ridge_bt_opts.goals_str,
                                   ridge_bt_opts.max_resolutions, ridge_bt_opts.seed,
                                   ridge_bt_opts.exploration_constant,
                                   ridge_bt_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
        size_t max_clauses           = 10000;
    } ridge_bt_fgt_opts;

    auto* ridge_bt_fgt_sub = app.add_subcommand(
        "ridge-bt-fgt",
        "Run the ridge solver with binary-tree CDCL and forgetting (evicts least-recently-fired clauses when over --max-clauses)");
    ridge_bt_fgt_sub->add_option("file", ridge_bt_fgt_opts.file, "CHC input file")->required();
    ridge_bt_fgt_sub->add_option("-g,--goal", ridge_bt_fgt_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    ridge_bt_fgt_sub->add_option("--max-resolutions", ridge_bt_fgt_opts.max_resolutions, "Max resolutions");
    ridge_bt_fgt_sub->add_option("--seed", ridge_bt_fgt_opts.seed, "RNG seed");
    ridge_bt_fgt_sub->add_option("--exploration-constant", ridge_bt_fgt_opts.exploration_constant, "MCTS exploration constant");
    ridge_bt_fgt_sub->add_option("--sim-progress-interval", ridge_bt_fgt_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    ridge_bt_fgt_sub->add_option("--max-clauses", ridge_bt_fgt_opts.max_clauses,
                          "Max live CDCL clauses; least-recently-fired are evicted when over limit");
    ridge_bt_fgt_sub->callback([&]() {
        ridge_bt_fgt_command_handler h(ridge_bt_fgt_opts.file, ridge_bt_fgt_opts.goals_str,
                                       ridge_bt_fgt_opts.max_resolutions, ridge_bt_fgt_opts.seed,
                                       ridge_bt_fgt_opts.exploration_constant,
                                       ridge_bt_fgt_opts.sim_progress_interval,
                                       ridge_bt_fgt_opts.max_clauses);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 15;
        size_t sim_progress_interval = 1000;
    } ridge_fc_opts;

    auto* ridge_fc_sub = app.add_subcommand(
        "ridge-fc",
        "Run the ridge solver with fewer-candidate rollout (MCTS decisions + joint elimination)");
    ridge_fc_sub->add_option("file", ridge_fc_opts.file, "CHC input file")->required();
    ridge_fc_sub->add_option("-g,--goal", ridge_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    ridge_fc_sub->add_option("--max-resolutions", ridge_fc_opts.max_resolutions, "Max resolutions");
    ridge_fc_sub->add_option("--seed", ridge_fc_opts.seed, "RNG seed");
    ridge_fc_sub->add_option("--exploration-constant", ridge_fc_opts.exploration_constant, "MCTS exploration constant");
    ridge_fc_sub->add_option("--sim-progress-interval", ridge_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    ridge_fc_sub->callback([&]() {
        ridge_fc_command_handler h(ridge_fc_opts.file, ridge_fc_opts.goals_str,
                                   ridge_fc_opts.max_resolutions, ridge_fc_opts.seed,
                                   ridge_fc_opts.exploration_constant,
                                   ridge_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_ridge_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_ridge_opts;

    auto* dbuct_ridge_sub = app.add_subcommand("dbuct-ridge", "Run the ridge solver with delayed-backtracking UCT (camps deep in the search tree instead of restarting from the root each sim)");
    dbuct_ridge_sub->add_option("file", dbuct_ridge_opts.file, "CHC input file")->required();
    dbuct_ridge_sub->add_option("-g,--goal", dbuct_ridge_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_ridge_sub->add_option("--max-resolutions", dbuct_ridge_opts.max_resolutions, "Max resolutions");
    dbuct_ridge_sub->add_option("--seed", dbuct_ridge_opts.seed, "RNG seed");
    dbuct_ridge_sub->add_option("--exploration-constant", dbuct_ridge_opts.exploration_constant, "MCTS exploration constant");
    dbuct_ridge_sub->add_option("--grant-k", dbuct_ridge_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_ridge_sub->add_option("--sim-progress-interval", dbuct_ridge_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_ridge_sub->callback([&]() {
        dbuct_ridge_command_handler h(dbuct_ridge_opts.file, dbuct_ridge_opts.goals_str,
                                      dbuct_ridge_opts.max_resolutions, dbuct_ridge_opts.seed,
                                      dbuct_ridge_opts.exploration_constant,
                                      dbuct_ridge_opts.grant_k,
                                      dbuct_ridge_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t budget                 = 1000;
        uint32_t seed                 = 0;
        std::optional<double> exploration_constant;
        double grant_k = dbuct_pns_berkelium_runtime::k_default_grant_k;
        pns_goal_chooser_weights goal_chooser_weights = dbuct_pns_berkelium_runtime::k_default_goal_chooser_weights;
        std::vector<std::string> guide_paths;
        std::vector<std::string> function_paths;
        size_t sim_progress_interval  = 1000;
    } dbuct_pns_berkelium_opts;

    auto* dbuct_pns_berkelium_sub = app.add_subcommand(
        "dbuct-pns-berkelium",
        "Run Berkelium: Gallium's search with guide files and a weighted choice of which goal to take next");
    dbuct_pns_berkelium_sub->add_option("file", dbuct_pns_berkelium_opts.file, "CHC input file")->required();
    dbuct_pns_berkelium_sub->add_option("-g,--goal", dbuct_pns_berkelium_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_pns_berkelium_sub->add_option("--budget", dbuct_pns_berkelium_opts.budget,
                          "New path nodes one episode may make before it stops as exhausted");
    dbuct_pns_berkelium_sub->add_option("--seed", dbuct_pns_berkelium_opts.seed, "RNG seed");
    dbuct_pns_berkelium_sub->add_option("--exploration-constant", dbuct_pns_berkelium_opts.exploration_constant,
                          "MCTS exploration constant (default: the budget)");
    dbuct_pns_berkelium_sub->add_option("--grant-k", dbuct_pns_berkelium_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_pns_berkelium_sub->add_option("--unit-goal-weight", dbuct_pns_berkelium_opts.goal_chooser_weights.unit,
                          "How often the next goal is the oldest pending unit goal, in proportion to the other "
                          "goal weights; 0 leaves it as a last resort")
        ->check(CLI::NonNegativeNumber);
    dbuct_pns_berkelium_sub->add_option("--guided-goal-weight", dbuct_pns_berkelium_opts.goal_chooser_weights.guided,
                          "How often the next goal is the guides' goal, in proportion to the other "
                          "goal weights; 0 leaves it as a last resort")
        ->check(CLI::NonNegativeNumber);
    dbuct_pns_berkelium_sub->add_option("--heuristic-goal-weight",
                          dbuct_pns_berkelium_opts.goal_chooser_weights.heuristic,
                          "How often the next goal is the heuristic's goal, in proportion to the other "
                          "goal weights; 0 leaves it as a last resort")
        ->check(CLI::NonNegativeNumber);
    dbuct_pns_berkelium_sub->add_option("--random-goal-weight", dbuct_pns_berkelium_opts.goal_chooser_weights.random,
                          "How often the next goal is any goal at random, in proportion to the other "
                          "goal weights; 0 leaves it as a last resort")
        ->check(CLI::NonNegativeNumber);
    dbuct_pns_berkelium_sub->add_option("--guide", dbuct_pns_berkelium_opts.guide_paths,
                          "Guide file to use; repeat it for more, asked in the order given (default: none)")
        ->allow_extra_args(false);
    dbuct_pns_berkelium_sub->add_option("--functions", dbuct_pns_berkelium_opts.function_paths,
                          "Function file the guides' guards call; repeat it for more (default: none)")
        ->allow_extra_args(false);
    dbuct_pns_berkelium_sub->add_option("--sim-progress-interval", dbuct_pns_berkelium_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_pns_berkelium_sub->callback([&]() {
        dbuct_pns_berkelium_command_handler h(dbuct_pns_berkelium_opts.file, dbuct_pns_berkelium_opts.goals_str,
                                              dbuct_pns_berkelium_opts.budget, dbuct_pns_berkelium_opts.seed,
                                              dbuct_pns_berkelium_opts.exploration_constant.has_value()
                                                  ? dbuct_pns_berkelium_opts.exploration_constant.value()
                                                  : static_cast<double>(dbuct_pns_berkelium_opts.budget),
                                              dbuct_pns_berkelium_opts.grant_k,
                                              dbuct_pns_berkelium_opts.goal_chooser_weights,
                                              dbuct_pns_berkelium_opts.guide_paths,
                                              dbuct_pns_berkelium_opts.function_paths,
                                              dbuct_pns_berkelium_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t budget                 = 1000;
        uint32_t seed                 = 0;
        std::optional<double> exploration_constant;
        double grant_k = dbuct_pns_gallium_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_pns_gallium_opts;

    auto* dbuct_pns_gallium_sub = app.add_subcommand(
        "dbuct-pns-gallium",
        "Run Gallium, the first prefix-nogood solver: most constrained goal first, failed path prefixes as nogoods, "
        "backjumping with DBUCT");
    dbuct_pns_gallium_sub->add_option("file", dbuct_pns_gallium_opts.file, "CHC input file")->required();
    dbuct_pns_gallium_sub->add_option("-g,--goal", dbuct_pns_gallium_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_pns_gallium_sub->add_option("--budget", dbuct_pns_gallium_opts.budget,
                          "New path nodes one episode may make before it stops as exhausted");
    dbuct_pns_gallium_sub->add_option("--seed", dbuct_pns_gallium_opts.seed, "RNG seed");
    dbuct_pns_gallium_sub->add_option("--exploration-constant", dbuct_pns_gallium_opts.exploration_constant,
                          "MCTS exploration constant (default: the budget)");
    dbuct_pns_gallium_sub->add_option("--grant-k", dbuct_pns_gallium_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_pns_gallium_sub->add_option("--sim-progress-interval", dbuct_pns_gallium_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_pns_gallium_sub->callback([&]() {
        dbuct_pns_gallium_command_handler h(dbuct_pns_gallium_opts.file, dbuct_pns_gallium_opts.goals_str,
                                            dbuct_pns_gallium_opts.budget, dbuct_pns_gallium_opts.seed,
                                            dbuct_pns_gallium_opts.exploration_constant.has_value()
                                                ? dbuct_pns_gallium_opts.exploration_constant.value()
                                                : static_cast<double>(dbuct_pns_gallium_opts.budget),
                                            dbuct_pns_gallium_opts.grant_k,
                                            dbuct_pns_gallium_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t budget                 = 1000;
        uint32_t seed                 = 0;
        std::optional<double> exploration_constant;
        double grant_k = dbuct_pns_uranium_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_pns_uranium_opts;

    auto* dbuct_pns_uranium_sub = app.add_subcommand(
        "dbuct-pns-uranium",
        "Run Uranium: Gallium's search, erasing everything kept below each nogood it learns (path nodes, goal "
        "choices, nogoods, DBUCT tree nodes); progress lines add what was erased");
    dbuct_pns_uranium_sub->add_option("file", dbuct_pns_uranium_opts.file, "CHC input file")->required();
    dbuct_pns_uranium_sub->add_option("-g,--goal", dbuct_pns_uranium_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_pns_uranium_sub->add_option("--budget", dbuct_pns_uranium_opts.budget,
                          "New path nodes one episode may make before it stops as exhausted");
    dbuct_pns_uranium_sub->add_option("--seed", dbuct_pns_uranium_opts.seed, "RNG seed");
    dbuct_pns_uranium_sub->add_option("--exploration-constant", dbuct_pns_uranium_opts.exploration_constant,
                          "MCTS exploration constant (default: the budget)");
    dbuct_pns_uranium_sub->add_option("--grant-k", dbuct_pns_uranium_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_pns_uranium_sub->add_option("--sim-progress-interval", dbuct_pns_uranium_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_pns_uranium_sub->callback([&]() {
        dbuct_pns_uranium_command_handler h(dbuct_pns_uranium_opts.file, dbuct_pns_uranium_opts.goals_str,
                                            dbuct_pns_uranium_opts.budget, dbuct_pns_uranium_opts.seed,
                                            dbuct_pns_uranium_opts.exploration_constant.has_value()
                                                ? dbuct_pns_uranium_opts.exploration_constant.value()
                                                : static_cast<double>(dbuct_pns_uranium_opts.budget),
                                            dbuct_pns_uranium_opts.grant_k,
                                            dbuct_pns_uranium_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t budget                 = 1000;
        uint32_t seed                 = 0;
        std::optional<double> exploration_constant;
        double grant_k = dbuct_pns_plutonium_runtime::k_default_grant_k;
        size_t memory_budget_mb       = 4096;
        std::string cache_dir         = "/var/tmp";
        size_t sim_progress_interval  = 1000;
    } dbuct_pns_plutonium_opts;

    auto* dbuct_pns_plutonium_sub = app.add_subcommand(
        "dbuct-pns-plutonium",
        "Run Plutonium: Uranium's search with path nodes and the DBUCT tree in a file under --cache-dir, paging the "
        "least recently touched parts out while resident memory is over --memory-budget-mb");
    dbuct_pns_plutonium_sub->add_option("file", dbuct_pns_plutonium_opts.file, "CHC input file")->required();
    dbuct_pns_plutonium_sub->add_option("-g,--goal", dbuct_pns_plutonium_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_pns_plutonium_sub->add_option("--budget", dbuct_pns_plutonium_opts.budget,
                          "New path nodes one episode may make before it stops as exhausted");
    dbuct_pns_plutonium_sub->add_option("--seed", dbuct_pns_plutonium_opts.seed, "RNG seed");
    dbuct_pns_plutonium_sub->add_option("--exploration-constant", dbuct_pns_plutonium_opts.exploration_constant,
                          "MCTS exploration constant (default: the budget)");
    dbuct_pns_plutonium_sub->add_option("--grant-k", dbuct_pns_plutonium_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_pns_plutonium_sub->add_option("--memory-budget-mb", dbuct_pns_plutonium_opts.memory_budget_mb,
                          "Resident memory, in MiB, above which stored path and tree nodes are paged out to the file");
    dbuct_pns_plutonium_sub->add_option("--cache-dir", dbuct_pns_plutonium_opts.cache_dir,
                          "Directory for the cache file (unlinked once made, so nothing is left behind)");
    dbuct_pns_plutonium_sub->add_option("--sim-progress-interval", dbuct_pns_plutonium_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_pns_plutonium_sub->callback([&]() {
        dbuct_pns_plutonium_command_handler h(dbuct_pns_plutonium_opts.file, dbuct_pns_plutonium_opts.goals_str,
                                              dbuct_pns_plutonium_opts.budget, dbuct_pns_plutonium_opts.seed,
                                              dbuct_pns_plutonium_opts.exploration_constant.has_value()
                                                ? dbuct_pns_plutonium_opts.exploration_constant.value()
                                                : static_cast<double>(dbuct_pns_plutonium_opts.budget),
                                              dbuct_pns_plutonium_opts.grant_k,
                                              dbuct_pns_plutonium_opts.memory_budget_mb << 20,
                                              dbuct_pns_plutonium_opts.cache_dir,
                                              dbuct_pns_plutonium_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t budget                 = 1000;
        uint32_t seed                 = 0;
        std::optional<double> exploration_constant;
        double grant_k = dbuct_pns_curium_runtime::k_default_grant_k;
        std::vector<std::string> tabled_names;
        bool table_all                = false;
        size_t sim_progress_interval  = 1000;
    } dbuct_pns_curium_opts;

    auto* dbuct_pns_curium_sub = app.add_subcommand(
        "dbuct-pns-curium",
        "Run Curium: Gallium's search with tabling. Every goal that makes the same call to a tabled predicate shares one "
        "table of answers, so recursion through it ends when its answers do");
    dbuct_pns_curium_sub->add_option("file", dbuct_pns_curium_opts.file, "CHC input file")->required();
    dbuct_pns_curium_sub->add_option("-g,--goal", dbuct_pns_curium_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_pns_curium_sub->add_option("--budget", dbuct_pns_curium_opts.budget,
                          "New path nodes one episode may make before it stops as exhausted");
    dbuct_pns_curium_sub->add_option("--seed", dbuct_pns_curium_opts.seed, "RNG seed");
    dbuct_pns_curium_sub->add_option("--exploration-constant", dbuct_pns_curium_opts.exploration_constant,
                          "MCTS exploration constant (default: the budget)");
    dbuct_pns_curium_sub->add_option("--grant-k", dbuct_pns_curium_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_pns_curium_sub->add_option("--table", dbuct_pns_curium_opts.tabled_names,
                          "Predicate to table, by name (repeatable)")->allow_extra_args(false);
    dbuct_pns_curium_sub->add_flag("--table-all", dbuct_pns_curium_opts.table_all, "Table every predicate");
    dbuct_pns_curium_sub->add_option("--sim-progress-interval", dbuct_pns_curium_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_pns_curium_sub->callback([&]() {
        dbuct_pns_curium_command_handler h(dbuct_pns_curium_opts.file, dbuct_pns_curium_opts.goals_str,
                                           dbuct_pns_curium_opts.budget, dbuct_pns_curium_opts.seed,
                                           dbuct_pns_curium_opts.exploration_constant.has_value()
                                               ? dbuct_pns_curium_opts.exploration_constant.value()
                                               : static_cast<double>(dbuct_pns_curium_opts.budget),
                                           dbuct_pns_curium_opts.grant_k,
                                           dbuct_pns_curium_opts.tabled_names,
                                           dbuct_pns_curium_opts.table_all,
                                           dbuct_pns_curium_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_ridge_bt_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_ridge_bt_opts;

    auto* dbuct_ridge_bt_sub = app.add_subcommand(
        "dbuct-ridge-bt",
        "Run the ridge solver with delayed-backtracking UCT and binary-tree CDCL");
    dbuct_ridge_bt_sub->add_option("file", dbuct_ridge_bt_opts.file, "CHC input file")->required();
    dbuct_ridge_bt_sub->add_option("-g,--goal", dbuct_ridge_bt_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_ridge_bt_sub->add_option("--max-resolutions", dbuct_ridge_bt_opts.max_resolutions, "Max resolutions");
    dbuct_ridge_bt_sub->add_option("--seed", dbuct_ridge_bt_opts.seed, "RNG seed");
    dbuct_ridge_bt_sub->add_option("--exploration-constant", dbuct_ridge_bt_opts.exploration_constant, "MCTS exploration constant");
    dbuct_ridge_bt_sub->add_option("--grant-k", dbuct_ridge_bt_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_ridge_bt_sub->add_option("--sim-progress-interval", dbuct_ridge_bt_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_ridge_bt_sub->callback([&]() {
        dbuct_ridge_bt_command_handler h(dbuct_ridge_bt_opts.file, dbuct_ridge_bt_opts.goals_str,
                                         dbuct_ridge_bt_opts.max_resolutions, dbuct_ridge_bt_opts.seed,
                                         dbuct_ridge_bt_opts.exploration_constant,
                                         dbuct_ridge_bt_opts.grant_k,
                                         dbuct_ridge_bt_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_ridge_fgt_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
        size_t max_clauses            = dbuct_ridge_fgt_runtime::k_default_max_clauses;
    } dbuct_ridge_fgt_opts;

    auto* dbuct_ridge_fgt_sub = app.add_subcommand(
        "dbuct-ridge-fgt",
        "Run the ridge solver with delayed-backtracking UCT and forgetting CDCL (evicts least-recently-fired clauses when over --max-clauses)");
    dbuct_ridge_fgt_sub->add_option("file", dbuct_ridge_fgt_opts.file, "CHC input file")->required();
    dbuct_ridge_fgt_sub->add_option("-g,--goal", dbuct_ridge_fgt_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_ridge_fgt_sub->add_option("--max-resolutions", dbuct_ridge_fgt_opts.max_resolutions, "Max resolutions");
    dbuct_ridge_fgt_sub->add_option("--seed", dbuct_ridge_fgt_opts.seed, "RNG seed");
    dbuct_ridge_fgt_sub->add_option("--exploration-constant", dbuct_ridge_fgt_opts.exploration_constant, "MCTS exploration constant");
    dbuct_ridge_fgt_sub->add_option("--grant-k", dbuct_ridge_fgt_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_ridge_fgt_sub->add_option("--sim-progress-interval", dbuct_ridge_fgt_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_ridge_fgt_sub->add_option("--max-clauses", dbuct_ridge_fgt_opts.max_clauses,
                          "Max live CDCL clauses in evictable pool; least-recently-used are evicted when over limit");
    dbuct_ridge_fgt_sub->callback([&]() {
        dbuct_ridge_fgt_command_handler h(dbuct_ridge_fgt_opts.file, dbuct_ridge_fgt_opts.goals_str,
                                          dbuct_ridge_fgt_opts.max_resolutions, dbuct_ridge_fgt_opts.seed,
                                          dbuct_ridge_fgt_opts.exploration_constant,
                                          dbuct_ridge_fgt_opts.grant_k,
                                          dbuct_ridge_fgt_opts.sim_progress_interval,
                                          dbuct_ridge_fgt_opts.max_clauses);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_ridge_fc_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_ridge_fc_opts;

    auto* dbuct_ridge_fc_sub = app.add_subcommand(
        "dbuct-ridge-fc",
        "Run the ridge solver with delayed-backtracking UCT and fewer-candidate rollout");
    dbuct_ridge_fc_sub->add_option("file", dbuct_ridge_fc_opts.file, "CHC input file")->required();
    dbuct_ridge_fc_sub->add_option("-g,--goal", dbuct_ridge_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_ridge_fc_sub->add_option("--max-resolutions", dbuct_ridge_fc_opts.max_resolutions, "Max resolutions");
    dbuct_ridge_fc_sub->add_option("--seed", dbuct_ridge_fc_opts.seed, "RNG seed");
    dbuct_ridge_fc_sub->add_option("--exploration-constant", dbuct_ridge_fc_opts.exploration_constant, "MCTS exploration constant");
    dbuct_ridge_fc_sub->add_option("--grant-k", dbuct_ridge_fc_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_ridge_fc_sub->add_option("--sim-progress-interval", dbuct_ridge_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_ridge_fc_sub->callback([&]() {
        dbuct_ridge_fc_command_handler h(dbuct_ridge_fc_opts.file, dbuct_ridge_fc_opts.goals_str,
                                         dbuct_ridge_fc_opts.max_resolutions, dbuct_ridge_fc_opts.seed,
                                         dbuct_ridge_fc_opts.exploration_constant,
                                         dbuct_ridge_fc_opts.grant_k,
                                         dbuct_ridge_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_phoenix_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_phoenix_opts;

    auto* dbuct_phoenix_sub = app.add_subcommand(
        "dbuct-phoenix",
        "Run the phoenix solver with delayed-backtracking UCT (camps deep in the search tree instead of restarting from the root each sim)");
    dbuct_phoenix_sub->add_option("file", dbuct_phoenix_opts.file, "CHC input file")->required();
    dbuct_phoenix_sub->add_option("-g,--goal", dbuct_phoenix_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_phoenix_sub->add_option("--max-resolutions", dbuct_phoenix_opts.max_resolutions, "Max resolutions");
    dbuct_phoenix_sub->add_option("--seed", dbuct_phoenix_opts.seed, "RNG seed");
    dbuct_phoenix_sub->add_option("--exploration-constant", dbuct_phoenix_opts.exploration_constant, "MCTS exploration constant");
    dbuct_phoenix_sub->add_option("--grant-k", dbuct_phoenix_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_phoenix_sub->add_option("--sim-progress-interval", dbuct_phoenix_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_phoenix_sub->callback([&]() {
        dbuct_phoenix_command_handler h(dbuct_phoenix_opts.file, dbuct_phoenix_opts.goals_str,
                                        dbuct_phoenix_opts.max_resolutions, dbuct_phoenix_opts.seed,
                                        dbuct_phoenix_opts.exploration_constant,
                                        dbuct_phoenix_opts.grant_k,
                                        dbuct_phoenix_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 15;
        double grant_k = dbuct_phoenix_fc_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_phoenix_fc_opts;

    auto* dbuct_phoenix_fc_sub = app.add_subcommand(
        "dbuct-phoenix-fc",
        "Run the phoenix solver with delayed-backtracking UCT and fewer-candidate rollout");
    dbuct_phoenix_fc_sub->add_option("file", dbuct_phoenix_fc_opts.file, "CHC input file")->required();
    dbuct_phoenix_fc_sub->add_option("-g,--goal", dbuct_phoenix_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_phoenix_fc_sub->add_option("--max-resolutions", dbuct_phoenix_fc_opts.max_resolutions, "Max resolutions");
    dbuct_phoenix_fc_sub->add_option("--seed", dbuct_phoenix_fc_opts.seed, "RNG seed");
    dbuct_phoenix_fc_sub->add_option("--exploration-constant", dbuct_phoenix_fc_opts.exploration_constant, "MCTS exploration constant");
    dbuct_phoenix_fc_sub->add_option("--grant-k", dbuct_phoenix_fc_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_phoenix_fc_sub->add_option("--sim-progress-interval", dbuct_phoenix_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_phoenix_fc_sub->callback([&]() {
        dbuct_phoenix_fc_command_handler h(dbuct_phoenix_fc_opts.file, dbuct_phoenix_fc_opts.goals_str,
                                           dbuct_phoenix_fc_opts.max_resolutions, dbuct_phoenix_fc_opts.seed,
                                           dbuct_phoenix_fc_opts.exploration_constant,
                                           dbuct_phoenix_fc_opts.grant_k,
                                           dbuct_phoenix_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 2;
        size_t sim_progress_interval = 1000;
    } horizon_opts;

    auto* horizon_sub = app.add_subcommand("horizon", "Run the horizon solver (MCTS + goal weights + joint elimination)");
    horizon_sub->add_option("file", horizon_opts.file, "CHC input file")->required();
    horizon_sub->add_option("-g,--goal", horizon_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    horizon_sub->add_option("--max-resolutions", horizon_opts.max_resolutions, "Max resolutions");
    horizon_sub->add_option("--seed", horizon_opts.seed, "RNG seed");
    horizon_sub->add_option("--exploration-constant", horizon_opts.exploration_constant, "MCTS exploration constant");
    horizon_sub->add_option("--sim-progress-interval", horizon_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    horizon_sub->callback([&]() {
        horizon_command_handler h(horizon_opts.file, horizon_opts.goals_str,
                                  horizon_opts.max_resolutions, horizon_opts.seed,
                                  horizon_opts.exploration_constant,
                                  horizon_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 2;
        size_t sim_progress_interval = 1000;
    } horizon_fc_opts;

    auto* horizon_fc_sub = app.add_subcommand(
        "horizon-fc",
        "Run the horizon solver with fewer-candidate rollout (MCTS + goal weights + joint elimination)");
    horizon_fc_sub->add_option("file", horizon_fc_opts.file, "CHC input file")->required();
    horizon_fc_sub->add_option("-g,--goal", horizon_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    horizon_fc_sub->add_option("--max-resolutions", horizon_fc_opts.max_resolutions, "Max resolutions");
    horizon_fc_sub->add_option("--seed", horizon_fc_opts.seed, "RNG seed");
    horizon_fc_sub->add_option("--exploration-constant", horizon_fc_opts.exploration_constant, "MCTS exploration constant");
    horizon_fc_sub->add_option("--sim-progress-interval", horizon_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    horizon_fc_sub->callback([&]() {
        horizon_fc_command_handler h(horizon_fc_opts.file, horizon_fc_opts.goals_str,
                                     horizon_fc_opts.max_resolutions, horizon_fc_opts.seed,
                                     horizon_fc_opts.exploration_constant,
                                     horizon_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 2;
        double grant_k = dbuct_horizon_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_horizon_opts;

    auto* dbuct_horizon_sub = app.add_subcommand("dbuct-horizon", "Run the horizon solver with delayed-backtracking UCT (camps deep in the search tree instead of restarting from the root each sim)");
    dbuct_horizon_sub->add_option("file", dbuct_horizon_opts.file, "CHC input file")->required();
    dbuct_horizon_sub->add_option("-g,--goal", dbuct_horizon_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_horizon_sub->add_option("--max-resolutions", dbuct_horizon_opts.max_resolutions, "Max resolutions");
    dbuct_horizon_sub->add_option("--seed", dbuct_horizon_opts.seed, "RNG seed");
    dbuct_horizon_sub->add_option("--exploration-constant", dbuct_horizon_opts.exploration_constant, "MCTS exploration constant");
    dbuct_horizon_sub->add_option("--grant-k", dbuct_horizon_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_horizon_sub->add_option("--sim-progress-interval", dbuct_horizon_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_horizon_sub->callback([&]() {
        dbuct_horizon_command_handler h(dbuct_horizon_opts.file, dbuct_horizon_opts.goals_str,
                                        dbuct_horizon_opts.max_resolutions, dbuct_horizon_opts.seed,
                                        dbuct_horizon_opts.exploration_constant,
                                        dbuct_horizon_opts.grant_k,
                                        dbuct_horizon_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 2;
        double grant_k = dbuct_horizon_fc_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_horizon_fc_opts;

    auto* dbuct_horizon_fc_sub = app.add_subcommand(
        "dbuct-horizon-fc",
        "Run the horizon solver with delayed-backtracking UCT and fewer-candidate rollout");
    dbuct_horizon_fc_sub->add_option("file", dbuct_horizon_fc_opts.file, "CHC input file")->required();
    dbuct_horizon_fc_sub->add_option("-g,--goal", dbuct_horizon_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_horizon_fc_sub->add_option("--max-resolutions", dbuct_horizon_fc_opts.max_resolutions, "Max resolutions");
    dbuct_horizon_fc_sub->add_option("--seed", dbuct_horizon_fc_opts.seed, "RNG seed");
    dbuct_horizon_fc_sub->add_option("--exploration-constant", dbuct_horizon_fc_opts.exploration_constant, "MCTS exploration constant");
    dbuct_horizon_fc_sub->add_option("--grant-k", dbuct_horizon_fc_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_horizon_fc_sub->add_option("--sim-progress-interval", dbuct_horizon_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_horizon_fc_sub->callback([&]() {
        dbuct_horizon_fc_command_handler h(dbuct_horizon_fc_opts.file, dbuct_horizon_fc_opts.goals_str,
                                           dbuct_horizon_fc_opts.max_resolutions, dbuct_horizon_fc_opts.seed,
                                           dbuct_horizon_fc_opts.exploration_constant,
                                           dbuct_horizon_fc_opts.grant_k,
                                           dbuct_horizon_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 2;
        double work_decay_k          = 0.2;
        double work_decay_j          = 10.0;
        size_t sim_progress_interval = 1000;
    } quell_opts;

    auto* quell_sub = app.add_subcommand("quell", "Run the quell solver (MCTS + goal work decay + joint elimination)");
    quell_sub->add_option("file", quell_opts.file, "CHC input file")->required();
    quell_sub->add_option("-g,--goal", quell_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    quell_sub->add_option("--max-resolutions", quell_opts.max_resolutions, "Max resolutions");
    quell_sub->add_option("--seed", quell_opts.seed, "RNG seed");
    quell_sub->add_option("--exploration-constant", quell_opts.exploration_constant, "MCTS exploration constant");
    quell_sub->add_option("--work-decay-k", quell_opts.work_decay_k, "Goal work decay k");
    quell_sub->add_option("--work-decay-j", quell_opts.work_decay_j, "Goal work decay j");
    quell_sub->add_option("--sim-progress-interval", quell_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    quell_sub->callback([&]() {
        quell_command_handler h(quell_opts.file, quell_opts.goals_str,
                                quell_opts.max_resolutions, quell_opts.seed,
                                quell_opts.exploration_constant,
                                quell_opts.work_decay_k,
                                quell_opts.work_decay_j,
                                quell_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double exploration_constant  = 2;
        double work_decay_k          = 0.2;
        double work_decay_j          = 10.0;
        size_t sim_progress_interval = 1000;
    } quell_fc_opts;

    auto* quell_fc_sub = app.add_subcommand(
        "quell-fc",
        "Run the quell solver with fewer-candidate rollout (MCTS + goal work decay + joint elimination)");
    quell_fc_sub->add_option("file", quell_fc_opts.file, "CHC input file")->required();
    quell_fc_sub->add_option("-g,--goal", quell_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    quell_fc_sub->add_option("--max-resolutions", quell_fc_opts.max_resolutions, "Max resolutions");
    quell_fc_sub->add_option("--seed", quell_fc_opts.seed, "RNG seed");
    quell_fc_sub->add_option("--exploration-constant", quell_fc_opts.exploration_constant, "MCTS exploration constant");
    quell_fc_sub->add_option("--work-decay-k", quell_fc_opts.work_decay_k, "Goal work decay k");
    quell_fc_sub->add_option("--work-decay-j", quell_fc_opts.work_decay_j, "Goal work decay j");
    quell_fc_sub->add_option("--sim-progress-interval", quell_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    quell_fc_sub->callback([&]() {
        quell_fc_command_handler h(quell_fc_opts.file, quell_fc_opts.goals_str,
                                   quell_fc_opts.max_resolutions, quell_fc_opts.seed,
                                   quell_fc_opts.exploration_constant,
                                   quell_fc_opts.work_decay_k,
                                   quell_fc_opts.work_decay_j,
                                   quell_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 2;
        double work_decay_k           = 0.2;
        double work_decay_j           = 10.0;
        double grant_k = dbuct_quell_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_quell_opts;

    auto* dbuct_quell_sub = app.add_subcommand("dbuct-quell", "Run the quell solver with delayed-backtracking UCT (camps deep in the search tree instead of restarting from the root each sim)");
    dbuct_quell_sub->add_option("file", dbuct_quell_opts.file, "CHC input file")->required();
    dbuct_quell_sub->add_option("-g,--goal", dbuct_quell_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_quell_sub->add_option("--max-resolutions", dbuct_quell_opts.max_resolutions, "Max resolutions");
    dbuct_quell_sub->add_option("--seed", dbuct_quell_opts.seed, "RNG seed");
    dbuct_quell_sub->add_option("--exploration-constant", dbuct_quell_opts.exploration_constant, "MCTS exploration constant");
    dbuct_quell_sub->add_option("--work-decay-k", dbuct_quell_opts.work_decay_k, "Goal work decay k");
    dbuct_quell_sub->add_option("--work-decay-j", dbuct_quell_opts.work_decay_j, "Goal work decay j");
    dbuct_quell_sub->add_option("--grant-k", dbuct_quell_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_quell_sub->add_option("--sim-progress-interval", dbuct_quell_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_quell_sub->callback([&]() {
        dbuct_quell_command_handler h(dbuct_quell_opts.file, dbuct_quell_opts.goals_str,
                                      dbuct_quell_opts.max_resolutions, dbuct_quell_opts.seed,
                                      dbuct_quell_opts.exploration_constant,
                                      dbuct_quell_opts.work_decay_k,
                                      dbuct_quell_opts.work_decay_j,
                                      dbuct_quell_opts.grant_k,
                                      dbuct_quell_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double exploration_constant   = 2;
        double work_decay_k           = 0.2;
        double work_decay_j           = 10.0;
        double grant_k = dbuct_quell_fc_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_quell_fc_opts;

    auto* dbuct_quell_fc_sub = app.add_subcommand(
        "dbuct-quell-fc",
        "Run the quell solver with delayed-backtracking UCT and fewer-candidate rollout");
    dbuct_quell_fc_sub->add_option("file", dbuct_quell_fc_opts.file, "CHC input file")->required();
    dbuct_quell_fc_sub->add_option("-g,--goal", dbuct_quell_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_quell_fc_sub->add_option("--max-resolutions", dbuct_quell_fc_opts.max_resolutions, "Max resolutions");
    dbuct_quell_fc_sub->add_option("--seed", dbuct_quell_fc_opts.seed, "RNG seed");
    dbuct_quell_fc_sub->add_option("--exploration-constant", dbuct_quell_fc_opts.exploration_constant, "MCTS exploration constant");
    dbuct_quell_fc_sub->add_option("--work-decay-k", dbuct_quell_fc_opts.work_decay_k, "Goal work decay k");
    dbuct_quell_fc_sub->add_option("--work-decay-j", dbuct_quell_fc_opts.work_decay_j, "Goal work decay j");
    dbuct_quell_fc_sub->add_option("--grant-k", dbuct_quell_fc_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_quell_fc_sub->add_option("--sim-progress-interval", dbuct_quell_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_quell_fc_sub->callback([&]() {
        dbuct_quell_fc_command_handler h(dbuct_quell_fc_opts.file, dbuct_quell_fc_opts.goals_str,
                                         dbuct_quell_fc_opts.max_resolutions, dbuct_quell_fc_opts.seed,
                                         dbuct_quell_fc_opts.exploration_constant,
                                         dbuct_quell_fc_opts.work_decay_k,
                                         dbuct_quell_fc_opts.work_decay_j,
                                         dbuct_quell_fc_opts.grant_k,
                                         dbuct_quell_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double ridge_exploration_constant = 15;
        double horizon_exploration_constant = 2;
        size_t sim_progress_interval = 1000;
    } genius_opts;

    auto* genius_sub = app.add_subcommand("genius", "Run the genius solver (MCTS + per-node reward: cgw for rule nodes, ridge for goal nodes)");
    genius_sub->add_option("file", genius_opts.file, "CHC input file")->required();
    genius_sub->add_option("-g,--goal", genius_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    genius_sub->add_option("--max-resolutions", genius_opts.max_resolutions, "Max resolutions");
    genius_sub->add_option("--seed", genius_opts.seed, "RNG seed");
    genius_sub->add_option("--ridge-exploration-constant", genius_opts.ridge_exploration_constant,
                          "MCTS exploration constant for ridge (goal-nav) nodes");
    genius_sub->add_option("--horizon-exploration-constant", genius_opts.horizon_exploration_constant,
                          "MCTS exploration constant for horizon (rule-choice) nodes");
    genius_sub->add_option("--sim-progress-interval", genius_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    genius_sub->callback([&]() {
        genius_command_handler h(genius_opts.file, genius_opts.goals_str,
                                 genius_opts.max_resolutions, genius_opts.seed,
                                 genius_opts.ridge_exploration_constant,
                                 genius_opts.horizon_exploration_constant,
                                 genius_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions       = 1000;
        uint32_t seed                = 0;
        double ridge_exploration_constant = 15;
        double horizon_exploration_constant = 2;
        size_t sim_progress_interval = 1000;
    } genius_fc_opts;

    auto* genius_fc_sub = app.add_subcommand(
        "genius-fc",
        "Run the genius solver with fewer-candidate rollout (MCTS + dual reward + joint elimination)");
    genius_fc_sub->add_option("file", genius_fc_opts.file, "CHC input file")->required();
    genius_fc_sub->add_option("-g,--goal", genius_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    genius_fc_sub->add_option("--max-resolutions", genius_fc_opts.max_resolutions, "Max resolutions");
    genius_fc_sub->add_option("--seed", genius_fc_opts.seed, "RNG seed");
    genius_fc_sub->add_option("--ridge-exploration-constant", genius_fc_opts.ridge_exploration_constant,
                          "MCTS exploration constant for ridge (goal-nav) nodes");
    genius_fc_sub->add_option("--horizon-exploration-constant", genius_fc_opts.horizon_exploration_constant,
                          "MCTS exploration constant for horizon (rule-choice) nodes");
    genius_fc_sub->add_option("--sim-progress-interval", genius_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    genius_fc_sub->callback([&]() {
        genius_fc_command_handler h(genius_fc_opts.file, genius_fc_opts.goals_str,
                                    genius_fc_opts.max_resolutions, genius_fc_opts.seed,
                                    genius_fc_opts.ridge_exploration_constant,
                                    genius_fc_opts.horizon_exploration_constant,
                                    genius_fc_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double ridge_exploration_constant = 15;
        double horizon_exploration_constant = 2;
        double grant_k = dbuct_genius_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_genius_opts;

    auto* dbuct_genius_sub = app.add_subcommand("dbuct-genius", "Run the genius solver with delayed-backtracking UCT (camps deep in the search tree instead of restarting from the root each sim)");
    dbuct_genius_sub->add_option("file", dbuct_genius_opts.file, "CHC input file")->required();
    dbuct_genius_sub->add_option("-g,--goal", dbuct_genius_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_genius_sub->add_option("--max-resolutions", dbuct_genius_opts.max_resolutions, "Max resolutions");
    dbuct_genius_sub->add_option("--seed", dbuct_genius_opts.seed, "RNG seed");
    dbuct_genius_sub->add_option("--ridge-exploration-constant", dbuct_genius_opts.ridge_exploration_constant,
                          "MCTS exploration constant for ridge (goal-nav) nodes");
    dbuct_genius_sub->add_option("--horizon-exploration-constant", dbuct_genius_opts.horizon_exploration_constant,
                          "MCTS exploration constant for horizon (rule-choice) nodes");
    dbuct_genius_sub->add_option("--grant-k", dbuct_genius_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_genius_sub->add_option("--sim-progress-interval", dbuct_genius_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_genius_sub->callback([&]() {
        dbuct_genius_command_handler h(dbuct_genius_opts.file, dbuct_genius_opts.goals_str,
                                       dbuct_genius_opts.max_resolutions, dbuct_genius_opts.seed,
                                       dbuct_genius_opts.ridge_exploration_constant,
                                       dbuct_genius_opts.horizon_exploration_constant,
                                       dbuct_genius_opts.grant_k,
                                       dbuct_genius_opts.sim_progress_interval);
        h();
    });

    struct {
        std::string file;
        std::string goals_str;
        size_t max_resolutions        = 1000;
        uint32_t seed                 = 0;
        double ridge_exploration_constant = 15;
        double horizon_exploration_constant = 2;
        double grant_k = dbuct_genius_fc_runtime::k_default_grant_k;
        size_t sim_progress_interval  = 1000;
    } dbuct_genius_fc_opts;

    auto* dbuct_genius_fc_sub = app.add_subcommand(
        "dbuct-genius-fc",
        "Run the genius solver with delayed-backtracking UCT and fewer-candidate rollout");
    dbuct_genius_fc_sub->add_option("file", dbuct_genius_fc_opts.file, "CHC input file")->required();
    dbuct_genius_fc_sub->add_option("-g,--goal", dbuct_genius_fc_opts.goals_str, "Goal body string, e.g. \"p(X), q(X)\"")->required();
    dbuct_genius_fc_sub->add_option("--max-resolutions", dbuct_genius_fc_opts.max_resolutions, "Max resolutions");
    dbuct_genius_fc_sub->add_option("--seed", dbuct_genius_fc_opts.seed, "RNG seed");
    dbuct_genius_fc_sub->add_option("--ridge-exploration-constant", dbuct_genius_fc_opts.ridge_exploration_constant,
                          "MCTS exploration constant for ridge (goal-nav) nodes");
    dbuct_genius_fc_sub->add_option("--horizon-exploration-constant", dbuct_genius_fc_opts.horizon_exploration_constant,
                          "MCTS exploration constant for horizon (rule-choice) nodes");
    dbuct_genius_fc_sub->add_option("--grant-k", dbuct_genius_fc_opts.grant_k,
                          "DBUCT visit-proportional grant k (grant = 1 + k * visits; larger camps longer)");
    dbuct_genius_fc_sub->add_option("--sim-progress-interval", dbuct_genius_fc_opts.sim_progress_interval,
                          "Print sim progress every N sims (0 disables)");
    dbuct_genius_fc_sub->callback([&]() {
        dbuct_genius_fc_command_handler h(dbuct_genius_fc_opts.file, dbuct_genius_fc_opts.goals_str,
                                          dbuct_genius_fc_opts.max_resolutions, dbuct_genius_fc_opts.seed,
                                          dbuct_genius_fc_opts.ridge_exploration_constant,
                                          dbuct_genius_fc_opts.horizon_exploration_constant,
                                          dbuct_genius_fc_opts.grant_k,
                                          dbuct_genius_fc_opts.sim_progress_interval);
        h();
    });


    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        return app.exit(e);
    } catch (const std::runtime_error& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
