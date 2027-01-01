// command_handler: parameterized tests for basic_command_handler, ridge_command_handler,
// ridge_bt_command_handler, ridge_bt_fgt_command_handler, ridge_fc_command_handler,
// horizon_command_handler, genius_command_handler, quell_command_handler,
// dbuct_ridge_bt_command_handler, and dbuct_* (including quell-fc / dbuct-quell / dbuct-quell-fc, and the
// prefix-nogood solvers dbuct-pns-gallium / dbuct-pns-uranium / dbuct-pns-plutonium /
// dbuct-pns-curium / dbuct-pns-berkelium).
// Example DBs under cli/examples/.

#include <sstream>
#include <string>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/basic_command_handler.hpp"
#include "infrastructure/dbuct_genius_command_handler.hpp"
#include "infrastructure/dbuct_genius_fc_command_handler.hpp"
#include "infrastructure/dbuct_horizon_command_handler.hpp"
#include "infrastructure/dbuct_horizon_fc_command_handler.hpp"
#include "infrastructure/dbuct_pns_berkelium_command_handler.hpp"
#include "infrastructure/dbuct_pns_curium_command_handler.hpp"
#include "infrastructure/dbuct_pns_gallium_command_handler.hpp"
#include "infrastructure/dbuct_pns_uranium_command_handler.hpp"
#include "infrastructure/dbuct_pns_plutonium_command_handler.hpp"
#include "infrastructure/dbuct_quell_command_handler.hpp"
#include "infrastructure/dbuct_quell_fc_command_handler.hpp"
#include "infrastructure/dbuct_ridge_bt_command_handler.hpp"
#include "infrastructure/dbuct_ridge_command_handler.hpp"
#include "infrastructure/dbuct_ridge_fc_command_handler.hpp"
#include "infrastructure/dbuct_ridge_fgt_command_handler.hpp"
#include "infrastructure/genius_command_handler.hpp"
#include "infrastructure/genius_fc_command_handler.hpp"
#include "infrastructure/horizon_command_handler.hpp"
#include "infrastructure/horizon_fc_command_handler.hpp"
#include "infrastructure/phoenix_command_handler.hpp"
#include "infrastructure/phoenix_fc_command_handler.hpp"
#include "infrastructure/dbuct_phoenix_command_handler.hpp"
#include "infrastructure/dbuct_phoenix_fc_command_handler.hpp"
#include "infrastructure/quell_command_handler.hpp"
#include "infrastructure/quell_fc_command_handler.hpp"
#include "infrastructure/ridge_fgt_command_handler.hpp"
#include "infrastructure/ridge_bt_command_handler.hpp"
#include "infrastructure/ridge_bt_fgt_command_handler.hpp"
#include "infrastructure/ridge_command_handler.hpp"
#include "infrastructure/ridge_fc_command_handler.hpp"

using ::testing::Ge;
using ::testing::HasSubstr;
using ::testing::Not;

// They match goals of the arithmetic example only. On the others they do nothing.
const std::vector<std::string> kGuides = {"cli/examples/arithmetic/guarded.guide",
                                         "cli/examples/arithmetic/arithmetic.guide"};
// The functions the guards of guarded.guide call.
const std::vector<std::string> kFunctions = {"cli/examples/arithmetic/terms.fn"};

enum class cli_solver_kind {
    basic,
    ridge, ridge_fgt, ridge_bt, ridge_bt_fgt, ridge_fc, phoenix, phoenix_fc,
    dbuct_phoenix, dbuct_phoenix_fc,
    dbuct_ridge, dbuct_ridge_bt, dbuct_ridge_fc, dbuct_ridge_fgt,
    horizon, horizon_fc, dbuct_horizon, dbuct_horizon_fc,
    quell, quell_fc, dbuct_quell, dbuct_quell_fc,
    genius, genius_fc, dbuct_genius, dbuct_genius_fc,
    dbuct_pns_gallium, dbuct_pns_uranium, dbuct_pns_plutonium,
    dbuct_pns_curium, dbuct_pns_curium_tabled,
    dbuct_pns_berkelium, dbuct_pns_berkelium_guided
};

struct CommandHandlerParamTest : public ::testing::TestWithParam<cli_solver_kind> {
    static constexpr size_t kMaxResolutions       = 1000;
    static constexpr uint32_t kSeed               = 0;
    static constexpr double kExplorationConstant  = 1.414;
    static constexpr double kGrantK               = 0.1;
    static constexpr double kWorkDecayK           = 0.2;
    static constexpr double kWorkDecayJ           = 10.0;
    static constexpr size_t kSimProgressInterval  = 1000;
    static constexpr size_t kMaxClauses           = 10000;
    static constexpr size_t kMemoryBudgetBytes    = size_t(4096) << 20;
    static constexpr const char* kCacheDirectory  = "/var/tmp";
};

INSTANTIATE_TEST_SUITE_P(
    AllSolvers,
    CommandHandlerParamTest,
    ::testing::Values(cli_solver_kind::basic,
                      cli_solver_kind::ridge, cli_solver_kind::ridge_fgt,
                      cli_solver_kind::ridge_bt, cli_solver_kind::ridge_bt_fgt, cli_solver_kind::ridge_fc,
                      cli_solver_kind::phoenix, cli_solver_kind::phoenix_fc,
                      cli_solver_kind::dbuct_phoenix, cli_solver_kind::dbuct_phoenix_fc,
                      cli_solver_kind::dbuct_ridge, cli_solver_kind::dbuct_ridge_bt, cli_solver_kind::dbuct_ridge_fc,
                      cli_solver_kind::dbuct_ridge_fgt,
                      cli_solver_kind::horizon, cli_solver_kind::horizon_fc,
                      cli_solver_kind::dbuct_horizon, cli_solver_kind::dbuct_horizon_fc,
                      cli_solver_kind::quell, cli_solver_kind::quell_fc,
                      cli_solver_kind::dbuct_quell, cli_solver_kind::dbuct_quell_fc,
                      cli_solver_kind::genius, cli_solver_kind::genius_fc,
                      cli_solver_kind::dbuct_genius, cli_solver_kind::dbuct_genius_fc,
                      cli_solver_kind::dbuct_pns_gallium, cli_solver_kind::dbuct_pns_uranium,
                      cli_solver_kind::dbuct_pns_plutonium,
                      cli_solver_kind::dbuct_pns_curium, cli_solver_kind::dbuct_pns_curium_tabled,
                      cli_solver_kind::dbuct_pns_berkelium, cli_solver_kind::dbuct_pns_berkelium_guided),
    [](const auto& info) {
        switch (info.param) {
            case cli_solver_kind::basic:              return "basic";
            case cli_solver_kind::ridge:              return "ridge";
            case cli_solver_kind::ridge_fgt:          return "ridge_fgt";
            case cli_solver_kind::ridge_bt:           return "ridge_bt";
            case cli_solver_kind::ridge_bt_fgt:       return "ridge_bt_fgt";
            case cli_solver_kind::ridge_fc:           return "ridge_fc";
            case cli_solver_kind::phoenix:            return "phoenix";
            case cli_solver_kind::phoenix_fc:         return "phoenix_fc";
            case cli_solver_kind::dbuct_phoenix:      return "dbuct_phoenix";
            case cli_solver_kind::dbuct_phoenix_fc:   return "dbuct_phoenix_fc";
            case cli_solver_kind::dbuct_ridge:        return "dbuct_ridge";
            case cli_solver_kind::dbuct_ridge_bt:     return "dbuct_ridge_bt";
            case cli_solver_kind::dbuct_ridge_fc:     return "dbuct_ridge_fc";
            case cli_solver_kind::dbuct_ridge_fgt:    return "dbuct_ridge_fgt";
            case cli_solver_kind::horizon:            return "horizon";
            case cli_solver_kind::horizon_fc:         return "horizon_fc";
            case cli_solver_kind::dbuct_horizon:      return "dbuct_horizon";
            case cli_solver_kind::dbuct_horizon_fc:   return "dbuct_horizon_fc";
            case cli_solver_kind::quell:              return "quell";
            case cli_solver_kind::quell_fc:           return "quell_fc";
            case cli_solver_kind::dbuct_quell:        return "dbuct_quell";
            case cli_solver_kind::dbuct_quell_fc:     return "dbuct_quell_fc";
            case cli_solver_kind::genius:             return "genius";
            case cli_solver_kind::genius_fc:          return "genius_fc";
            case cli_solver_kind::dbuct_genius:       return "dbuct_genius";
            case cli_solver_kind::dbuct_genius_fc:    return "dbuct_genius_fc";
            case cli_solver_kind::dbuct_pns_gallium:  return "dbuct_pns_gallium";
            case cli_solver_kind::dbuct_pns_uranium:  return "dbuct_pns_uranium";
            case cli_solver_kind::dbuct_pns_plutonium: return "dbuct_pns_plutonium";
            case cli_solver_kind::dbuct_pns_curium:   return "dbuct_pns_curium";
            case cli_solver_kind::dbuct_pns_curium_tabled: return "dbuct_pns_curium_tabled";
            case cli_solver_kind::dbuct_pns_berkelium: return "dbuct_pns_berkelium";
            case cli_solver_kind::dbuct_pns_berkelium_guided: return "dbuct_pns_berkelium_guided";
        }
        return "unknown";
    });

namespace {

constexpr size_t kEnterLinesPerSolution = 1;

constexpr const char kBindingXEqA[] = "  X = a\n";
constexpr const char kBindingXEqB[] = "  X = b\n";
constexpr const char kBindingXEqC[] = "  X = c\n";
constexpr const char kBindingXEqBob[] = "  X = bob\n";
constexpr const char kBindingXEqLiz[] = "  X = liz\n";
constexpr const char kBindingXEqPat[] = "  X = pat\n";
constexpr const char kBindingXEqJim[] = "  X = jim\n";
constexpr const char kBindingXEqAnn[] = "  X = ann\n";
constexpr const char kBindingXEqTrue[] = "  X = true\n";
constexpr const char kBindingXEqFalse[] = "  X = false\n";
constexpr const char kBindingYEqTrue[] = "  Y = true\n";
constexpr const char kBindingXEqOne[] = "  X = 1\n";
constexpr const char kBindingXEqTwo[] = "  X = 2\n";
constexpr const char kBindingYEqTwo[] = "  Y = 2\n";
constexpr const char kBindingYEqThree[] = "  Y = 3\n";
constexpr const char kBindingXEqEmptyList[] = "  X = []\n";
constexpr const char kBindingXEqBinEmpty[] = "  X = bin([], [])\n";

size_t count_substr(const std::string& haystack, const std::string& needle) {
    size_t count = 0;
    size_t pos = 0;
    while ((pos = haystack.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

std::string stdin_for_solutions(size_t solution_count) {
    return std::string(solution_count * kEnterLinesPerSolution, '\n');
}

void construct_handler(const std::string& file, const std::string& goal, size_t max_res,
                       cli_solver_kind kind) {
    switch (kind) {
        case cli_solver_kind::basic:
            basic_command_handler(file, goal, max_res, CommandHandlerParamTest::kSeed);
            break;
        case cli_solver_kind::ridge:
            ridge_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::ridge_fgt:
            ridge_fgt_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses);
            break;
        case cli_solver_kind::ridge_bt:
            ridge_bt_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::ridge_bt_fgt:
            ridge_bt_fgt_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses);
            break;
        case cli_solver_kind::ridge_fc:
            ridge_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::phoenix:
            phoenix_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::phoenix_fc:
            phoenix_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_phoenix:
            dbuct_phoenix_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK);
            break;
        case cli_solver_kind::dbuct_phoenix_fc:
            dbuct_phoenix_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK);
            break;
        case cli_solver_kind::dbuct_ridge:
            dbuct_ridge_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_ridge_bt:
            dbuct_ridge_bt_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_ridge_fc:
            dbuct_ridge_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_ridge_fgt:
            dbuct_ridge_fgt_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses);
            break;
        case cli_solver_kind::horizon:
            horizon_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::horizon_fc:
            horizon_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_horizon:
            dbuct_horizon_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_horizon_fc:
            dbuct_horizon_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::quell:
            quell_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ);
            break;
        case cli_solver_kind::quell_fc:
            quell_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ);
            break;
        case cli_solver_kind::dbuct_quell:
            dbuct_quell_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ);
            break;
        case cli_solver_kind::dbuct_quell_fc:
            dbuct_quell_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ);
            break;
        case cli_solver_kind::genius:
            genius_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::genius_fc:
            genius_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_genius:
            dbuct_genius_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_genius_fc:
            dbuct_genius_fc_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant);
            break;
        case cli_solver_kind::dbuct_pns_gallium:
            dbuct_pns_gallium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_uranium:
            dbuct_pns_uranium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_plutonium:
            dbuct_pns_plutonium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kMemoryBudgetBytes, CommandHandlerParamTest::kCacheDirectory,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_curium:
            dbuct_pns_curium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK, {}, false,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_curium_tabled:
            dbuct_pns_curium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK, {}, true,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_berkelium:
            dbuct_pns_berkelium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, {}, {},
                CommandHandlerParamTest::kSimProgressInterval);
            break;
        case cli_solver_kind::dbuct_pns_berkelium_guided:
            dbuct_pns_berkelium_command_handler(
                file, goal, max_res, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, kGuides, kFunctions,
                CommandHandlerParamTest::kSimProgressInterval);
            break;
    }
}

std::string run_handler_capture(
    const std::string& file,
    const std::string& goal,
    size_t max_resolutions,
    const std::string& stdin_lines,
    cli_solver_kind kind) {
    std::ostringstream captured;
    std::istringstream fake_in(stdin_lines);
    std::streambuf* old_out = std::cout.rdbuf(captured.rdbuf());
    std::streambuf* old_in  = std::cin.rdbuf(fake_in.rdbuf());
    switch (kind) {
        case cli_solver_kind::basic:
            basic_command_handler(file, goal, max_resolutions, CommandHandlerParamTest::kSeed)();
            break;
        case cli_solver_kind::ridge:
            ridge_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::ridge_fgt:
            ridge_fgt_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses)();
            break;
        case cli_solver_kind::ridge_bt:
            ridge_bt_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::ridge_bt_fgt:
            ridge_bt_fgt_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses)();
            break;
        case cli_solver_kind::ridge_fc:
            ridge_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::phoenix:
            phoenix_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::phoenix_fc:
            phoenix_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_phoenix:
            dbuct_phoenix_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK)();
            break;
        case cli_solver_kind::dbuct_phoenix_fc:
            dbuct_phoenix_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK)();
            break;
        case cli_solver_kind::dbuct_ridge:
            dbuct_ridge_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_ridge_bt:
            dbuct_ridge_bt_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_ridge_fc:
            dbuct_ridge_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_ridge_fgt:
            dbuct_ridge_fgt_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval,
                CommandHandlerParamTest::kMaxClauses)();
            break;
        case cli_solver_kind::horizon:
            horizon_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::horizon_fc:
            horizon_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_horizon:
            dbuct_horizon_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_horizon_fc:
            dbuct_horizon_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::quell:
            quell_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ)();
            break;
        case cli_solver_kind::quell_fc:
            quell_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ)();
            break;
        case cli_solver_kind::dbuct_quell:
            dbuct_quell_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ)();
            break;
        case cli_solver_kind::dbuct_quell_fc:
            dbuct_quell_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kWorkDecayK,
                CommandHandlerParamTest::kWorkDecayJ)();
            break;
        case cli_solver_kind::genius:
            genius_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::genius_fc:
            genius_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_genius:
            dbuct_genius_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_genius_fc:
            dbuct_genius_fc_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant,
                CommandHandlerParamTest::kExplorationConstant)();
            break;
        case cli_solver_kind::dbuct_pns_gallium:
            dbuct_pns_gallium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_uranium:
            dbuct_pns_uranium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_plutonium:
            dbuct_pns_plutonium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                CommandHandlerParamTest::kMemoryBudgetBytes, CommandHandlerParamTest::kCacheDirectory,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_curium:
            dbuct_pns_curium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK, {}, false,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_curium_tabled:
            dbuct_pns_curium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK, {}, true,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_berkelium:
            dbuct_pns_berkelium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, {}, {},
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
        case cli_solver_kind::dbuct_pns_berkelium_guided:
            dbuct_pns_berkelium_command_handler(
                file, goal, max_resolutions, CommandHandlerParamTest::kSeed,
                CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, kGuides, kFunctions,
                CommandHandlerParamTest::kSimProgressInterval)();
            break;
    }
    std::cout.rdbuf(old_out);
    std::cin.rdbuf(old_in);
    return captured.str();
}

}  // namespace

// ---------------------------------------------------------------------------
// Construction (parse + session emplace must not throw)
// ---------------------------------------------------------------------------

TEST_P(CommandHandlerParamTest, ConstructsFromEqExample) {
    EXPECT_NO_THROW(construct_handler("cli/examples/eq/db.chc", "eq(a, a)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromAncestorExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/ancestor/db.chc", "ancestor(tom, bob)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromReachabilityExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/reachability/db.chc", "reach(0, X)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromMemberExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/member/db.chc", "member(X, [a, b, c])", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromSatExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/sat/db.chc", "or(true, X, Y)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromTreesExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/trees/db.chc", "in(X, bin([], []))", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromArithmeticExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/arithmetic/db.chc", "even(zero)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, ConstructsFromExprExample) {
    EXPECT_NO_THROW(construct_handler(
        "cli/examples/expr/db.chc", "eval(E, zero)", kMaxResolutions, GetParam()));
}

TEST_P(CommandHandlerParamTest, BadFileThrowsOnConstruction) {
    EXPECT_THROW(
        construct_handler("cli/examples/nonexistent/db.chc", "p(X)", kMaxResolutions, GetParam()),
        std::runtime_error);
}

TEST_P(CommandHandlerParamTest, BadGoalThrowsOnConstruction) {
    EXPECT_THROW(
        construct_handler("cli/examples/eq/db.chc", ":-", kMaxResolutions, GetParam()),
        std::runtime_error);
}

// ---------------------------------------------------------------------------
// operator() — solve loop via stdout
// ---------------------------------------------------------------------------

TEST_P(CommandHandlerParamTest, UnsatisfiableGoalRefutesWithoutSolvableTick) {
    static constexpr size_t kBudget = 64;
    const std::string out = run_handler_capture(
        "cli/examples/eq/db.chc", "eq(a, b)", kBudget, stdin_for_solutions(0), GetParam());
    EXPECT_THAT(out, HasSubstr("REFUTED"));
    EXPECT_THAT(out, Not(HasSubstr("SOLVED")));
}

TEST_P(CommandHandlerParamTest, EqGroundSolveThenRefute) {
    const std::string out = run_handler_capture(
        "cli/examples/eq/db.chc", "eq(a, a)", kMaxResolutions, stdin_for_solutions(1), GetParam());
    EXPECT_THAT(out, HasSubstr("SOLVED"));
    EXPECT_THAT(out, HasSubstr("REFUTED"));
    EXPECT_EQ(count_substr(out, "SOLVED"), 1u);
}

TEST_P(CommandHandlerParamTest, ArithmeticGroundGoalSolveThenRefute) {
    const std::string out = run_handler_capture(
        "cli/examples/arithmetic/db.chc", "even(zero)", kMaxResolutions, stdin_for_solutions(1),
        GetParam());
    EXPECT_THAT(out, HasSubstr("SOLVED"));
    EXPECT_THAT(out, HasSubstr("REFUTED"));
    EXPECT_EQ(count_substr(out, "SOLVED"), 1u);
}

TEST_P(CommandHandlerParamTest, TreesGoalEnumeratesTreeMembership) {
    const std::string out = run_handler_capture(
        "cli/examples/trees/db.chc", "in(X, bin([], []))", kMaxResolutions, stdin_for_solutions(5),
        GetParam());
    EXPECT_GE(count_substr(out, "SOLVED"), 2u);
    EXPECT_GE(count_substr(out, kBindingXEqEmptyList), 1u);
    EXPECT_GE(count_substr(out, kBindingXEqBinEmpty), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}

TEST_P(CommandHandlerParamTest, AncestorGoalPrintsVarBinding) {
    const std::string out = run_handler_capture(
        "cli/examples/ancestor/db.chc", "ancestor(tom, X)", kMaxResolutions, stdin_for_solutions(6),
        GetParam());
    EXPECT_EQ(count_substr(out, "SOLVED"), 5u);
    EXPECT_EQ(count_substr(out, kBindingXEqBob), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqLiz), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqPat), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqJim), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqAnn), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}

TEST_P(CommandHandlerParamTest, ReachabilityGoalVarsAppearInBindings) {
    const std::string out = run_handler_capture(
        "cli/examples/reachability/db.chc", "reach(0, X), reach(X, Y)", kMaxResolutions,
        stdin_for_solutions(4), GetParam());
    EXPECT_GE(count_substr(out, "SOLVED"), 3u);
    EXPECT_GE(count_substr(out, kBindingXEqOne), 1u);
    EXPECT_GE(count_substr(out, kBindingXEqTwo), 1u);
    EXPECT_GE(count_substr(out, kBindingYEqTwo), 1u);
    EXPECT_GE(count_substr(out, kBindingYEqThree), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}

TEST_P(CommandHandlerParamTest, MemberListEnumeratesThreeDistinctBindings) {
    static constexpr size_t kExpectedSolutions = 3;
    const std::string out = run_handler_capture(
        "cli/examples/member/db.chc", "member(X, [a, b, c])", kMaxResolutions,
        stdin_for_solutions(kExpectedSolutions + 1), GetParam());
    EXPECT_EQ(count_substr(out, "SOLVED"), kExpectedSolutions);
    EXPECT_EQ(count_substr(out, kBindingXEqA), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqB), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqC), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}

TEST_P(CommandHandlerParamTest, SatOrTrueEnumeratesMultipleSolutions) {
    const std::string out = run_handler_capture(
        "cli/examples/sat/db.chc", "or(true, X, Y)", kMaxResolutions, stdin_for_solutions(8),
        GetParam());
    EXPECT_EQ(count_substr(out, "SOLVED"), 2u);
    EXPECT_EQ(count_substr(out, kBindingXEqTrue), 1u);
    EXPECT_EQ(count_substr(out, kBindingYEqTrue), 2u);
    EXPECT_EQ(count_substr(out, kBindingXEqFalse), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}

TEST_P(CommandHandlerParamTest, SolveLoopPromptsBetweenSolutions) {
    const std::string out = run_handler_capture(
        "cli/examples/member/db.chc", "member(X, [a, b, c])", kMaxResolutions,
        stdin_for_solutions(3), GetParam());
    EXPECT_GE(count_substr(out, "[press Enter for next solution]"), 2u);
}

TEST_P(CommandHandlerParamTest, ExhaustionEndsWithRefuted) {
    const std::string out = run_handler_capture(
        "cli/examples/member/db.chc", "member(X, [a, b, c])", kMaxResolutions,
        stdin_for_solutions(10), GetParam());
    EXPECT_EQ(count_substr(out, "SOLVED"), 3u);
    EXPECT_EQ(count_substr(out, kBindingXEqA), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqB), 1u);
    EXPECT_EQ(count_substr(out, kBindingXEqC), 1u);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
    EXPECT_GT(out.rfind("REFUTED"), out.rfind("SOLVED"));
}

TEST(BerkeliumCommandHandlerTest, AMissingGuideThrowsOnConstruction) {
    EXPECT_THROW(
        dbuct_pns_berkelium_command_handler(
            "cli/examples/arithmetic/db.chc", "nat(X)", CommandHandlerParamTest::kMaxResolutions,
            CommandHandlerParamTest::kSeed, CommandHandlerParamTest::kExplorationConstant,
            CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability,
            std::vector<std::string>{"cli/examples/arithmetic/missing.guide"},
            std::vector<std::string>{},
            CommandHandlerParamTest::kSimProgressInterval),
        std::runtime_error);
}

TEST(BerkeliumCommandHandlerTest, AMissingFunctionFileThrowsOnConstruction) {
    EXPECT_THROW(
        dbuct_pns_berkelium_command_handler(
            "cli/examples/arithmetic/db.chc", "nat(X)", CommandHandlerParamTest::kMaxResolutions,
            CommandHandlerParamTest::kSeed, CommandHandlerParamTest::kExplorationConstant,
            CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, std::vector<std::string>{},
            std::vector<std::string>{"cli/examples/arithmetic/missing.fn"},
            CommandHandlerParamTest::kSimProgressInterval),
        std::runtime_error);
}

TEST(BerkeliumCommandHandlerTest, AGuideFileIsNoFunctionFile) {
    EXPECT_THROW(
        dbuct_pns_berkelium_command_handler(
            "cli/examples/arithmetic/db.chc", "nat(X)", CommandHandlerParamTest::kMaxResolutions,
            CommandHandlerParamTest::kSeed, CommandHandlerParamTest::kExplorationConstant,
            CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability, std::vector<std::string>{},
            std::vector<std::string>{"cli/examples/arithmetic/arithmetic.guide"},
            CommandHandlerParamTest::kSimProgressInterval),
        std::runtime_error);
}

// The factor pairs of six, with every guide guarded: 1 x 6, 2 x 3, 3 x 2 and 6 x 1.
TEST(BerkeliumCommandHandlerTest, GuardedGuidesFindEveryAnswerAndThenRefute) {
    const std::string six = "suc(suc(suc(suc(suc(suc(zero))))))";
    const std::string seven = "suc(" + six + ")";
    std::ostringstream captured;
    std::istringstream fake_in(stdin_for_solutions(4));
    std::streambuf* old_out = std::cout.rdbuf(captured.rdbuf());
    std::streambuf* old_in = std::cin.rdbuf(fake_in.rdbuf());
    dbuct_pns_berkelium_command_handler(
        "cli/examples/arithmetic/db.chc", "lt(X, " + seven + "), lt(Y, " + seven + "), mul(X, Y, " + six + ")",
        CommandHandlerParamTest::kMaxResolutions, CommandHandlerParamTest::kSeed,
        CommandHandlerParamTest::kExplorationConstant, CommandHandlerParamTest::kGrantK,
                dbuct_pns_berkelium_runtime::k_default_usual_goal_probability,
        std::vector<std::string>{"cli/examples/arithmetic/guarded.guide"}, kFunctions,
        CommandHandlerParamTest::kSimProgressInterval)();
    std::cout.rdbuf(old_out);
    std::cin.rdbuf(old_in);
    const std::string out = captured.str();
    EXPECT_EQ(count_substr(out, "SOLVED"), 4);
    EXPECT_THAT(out, HasSubstr("REFUTED"));
}
