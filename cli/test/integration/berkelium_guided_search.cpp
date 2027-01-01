// Integration: whole Berkelium searches, run through the command handler, with guide files whose guards call
// functions and unify.
//
// The contract checked here: a guide only says which goal to take first. Whatever its guard computes, binds or takes
// back, the search finds exactly the models it finds without any guide.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/dbuct_pns_berkelium_command_handler.hpp"

namespace {

struct BerkeliumGuidedSearchIntegrationTest : public ::testing::Test {
    static constexpr size_t k_frontier_budget = 100000;
    static constexpr uint32_t k_seed = 0;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_sim_progress_interval = 0;
    static constexpr const char* k_arithmetic = "cli/examples/arithmetic/db.chc";
    static constexpr const char* k_ancestor = "cli/examples/ancestor/db.chc";
    static constexpr const char* k_terms = "cli/examples/arithmetic/terms.fn";

    BerkeliumGuidedSearchIntegrationTest()
        : directory_(std::filesystem::temp_directory_path() / "atlas_berkelium_guided_search") {
        std::filesystem::create_directories(directory_);
        numbers_path_ = write("numbers.fn", R"(
            less(zero, suc(_)).
            less(suc(X), suc(Y)) => less(X, Y).

            plus(zero, Y, Z) => Z = Y.
            plus(suc(X), Y, Z) => plus(X, Y, R), Z = suc(R).

            times(zero, _, Z) => Z = zero.
            times(suc(X), Y, Z) => times(X, Y, P), plus(Y, P, Z).

            number(zero).
            number(T) | !?T => T =.. [suc, N], number(N).
        )");
    }

    ~BerkeliumGuidedSearchIntegrationTest() { std::filesystem::remove_all(directory_); }

    std::string write(const std::string& name, const std::string& text) {
        const std::string path = (directory_ / name).string();
        std::ofstream file(path);
        file << text;
        return path;
    }

    // A number as the search writes it: suc around zero that many times.
    std::string peano(size_t number) {
        std::string text = "zero";
        for (size_t i = 0; i < number; ++i)
            text = "suc(" + text + ")";
        return text;
    }

    // Runs the search to its end and gives what it printed.
    std::string run(const std::string& database, const std::string& goal, const std::vector<std::string>& guides) {
        std::ostringstream captured;
        std::istringstream enters(std::string(1000, '\n'));
        std::streambuf* old_out = std::cout.rdbuf(captured.rdbuf());
        std::streambuf* old_in = std::cin.rdbuf(enters.rdbuf());
        dbuct_pns_berkelium_command_handler(database, goal, k_frontier_budget, k_seed, k_exploration_constant,
                                            k_grant_k, guides, {k_terms, numbers_path_}, k_sim_progress_interval)();
        std::cout.rdbuf(old_out);
        std::cin.rdbuf(old_in);
        return captured.str();
    }

    // The models a search printed, each as the text of its bindings. The search must have run out.
    std::multiset<std::string> models(const std::string& printed) {
        const std::string separator = "[press Enter for next solution]";
        std::multiset<std::string> found;
        size_t start = 0;
        for (size_t end = printed.find(separator); end != std::string::npos; end = printed.find(separator, start)) {
            found.insert(printed.substr(start, end - start));
            start = end + separator.size();
        }
        EXPECT_EQ(printed.substr(start), "REFUTED\n") << printed;
        return found;
    }

    // Each guide file alone, and then all of them together, must leave the models of the goal as they are.
    void expect_guides_keep_models(const std::string& database, const std::string& goal, size_t model_count) {
        const std::multiset<std::string> unguided = models(run(database, goal, {}));
        EXPECT_EQ(unguided.size(), model_count) << goal;
        for (const std::string& guide_path : guide_paths_)
            EXPECT_EQ(models(run(database, goal, {guide_path})), unguided) << goal << " with " << guide_path;
        EXPECT_EQ(models(run(database, goal, guide_paths_)), unguided) << goal << " with every guide file";
    }

    // Guide files that between them use every condition: calls that compute, =, =.., ?, ! and !!.
    void write_guides() {
        guide_paths_.push_back(write("computing.guide", R"(
            mul(A, B, C) | number(A), number(B), times(A, B, P), !same(P, C).
            add(A, B, C) | number(A), number(B), plus(A, B, S), less(S, suc(suc(suc(zero)))).
        )"));
        guide_paths_.push_back(write("unifying.guide", R"(
            add(_, B, C) & mul(_, B, D) | C = D, !ground(C).
            lt(X, N) | X = zero, less(X, N).
            lt(X, N) & mul(X, _, _) | N = suc(M), M = suc(_), X = M.
        )"));
        guide_paths_.push_back(write("decomposing.guide", R"(
            lt(X, N) & mul(X, _, _) | ?X, N =.. [suc, M], known(M).
            mul(A, B, _) | T =.. [pair, A, B], T =.. [_, zero | _].
            G | G =.. [add | Args], Args = [_, _, Sum], known(Sum).
        )"));
        guide_paths_.push_back(write("negating.guide", R"(
            lt(X, N) | !!(X = zero), !!(N = suc(suc(_))), ?X.
            mul(A, B, C) | !(A = B), !!(unified(A, C, _)).
            G | !ground(G), !(G =.. [lt | _]).
        )"));
        guide_paths_.push_back(write("general.guide", R"(
            G | ground(G).
            G & H | apart(G, H), !same(G, H).
        )"));
    }

    std::filesystem::path directory_;
    std::string numbers_path_;
    std::vector<std::string> guide_paths_;
};

TEST_F(BerkeliumGuidedSearchIntegrationTest, SumsThatShareANumberAreTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_arithmetic, "add(X, Y, " + peano(4) + "), add(Y, Z, " + peano(3) + ")", 4);
}

TEST_F(BerkeliumGuidedSearchIntegrationTest, ASumFedIntoAnotherIsTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_arithmetic, "add(X, Y, Z), add(Z, X, " + peano(5) + ")", 3);
}

TEST_F(BerkeliumGuidedSearchIntegrationTest, EvenNumbersUnderABoundAreTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_arithmetic, "even(X), lt(X, " + peano(6) + "), add(X, Y, " + peano(5) + ")", 3);
}

TEST_F(BerkeliumGuidedSearchIntegrationTest, DifferencesUnderABoundAreTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_arithmetic, "sub(" + peano(5) + ", X, Y), lt(Y, " + peano(3) + ")", 3);
}

TEST_F(BerkeliumGuidedSearchIntegrationTest, TheLargerOfTwoNumbersIsTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_arithmetic, "add(X, Y, " + peano(3) + "), max(X, Y, M)", 4);
}

TEST_F(BerkeliumGuidedSearchIntegrationTest, AProblemTheGuidesWereNotWrittenForIsTheSameWithEveryGuide) {
    write_guides();
    expect_guides_keep_models(k_ancestor, "ancestor(tom, X)", 5);
    expect_guides_keep_models(k_ancestor, "ancestor(X, Y), ancestor(Y, jim)", 3);
}

// Without a guide the search does not run out on this goal in reasonable time. Each of these guides has a number
// picked from its bound before the mul is gone into, and then the search finds the four pairs and runs out.
TEST_F(BerkeliumGuidedSearchIntegrationTest, GuidesWithGuardsLetTheSearchForFactorsRunOut) {
    const std::string bound = peano(7);
    const std::string goal = "lt(X, " + bound + "), lt(Y, " + bound + "), mul(X, Y, " + peano(6) + ")";
    const std::vector<std::string> guides{
        write("shaped.guide", "lt(X, N) & mul(X, _, _) | N = suc(M), M = suc(_), X = M.\n"),
        write("taken_apart.guide", "lt(X, N) & mul(X, _, _) | ?X, N =.. [suc, M], known(M).\n"),
        write("computed.guide", "lt(X, N) & mul(X, _, _) | ?X, number(N), plus(N, N, D), less(N, D).\n"),
        write("twice_negated.guide", "lt(X, N) & mul(X, _, _) | !!(X = N), !!unified(X, N, _), ?X.\n")};
    const std::multiset<std::string> expected{
        "SOLVED\n  X = " + peano(1) + "\n  Y = " + peano(6) + "\n",
        "SOLVED\n  X = " + peano(2) + "\n  Y = " + peano(3) + "\n",
        "SOLVED\n  X = " + peano(3) + "\n  Y = " + peano(2) + "\n",
        "SOLVED\n  X = " + peano(6) + "\n  Y = " + peano(1) + "\n"};
    for (const std::string& guide_path : guides)
        EXPECT_EQ(models(run(k_arithmetic, goal, {guide_path})), expected) << guide_path;
}

// The guard calls a function nobody wrote, so it never holds, and the search goes on as if the guide were not there.
TEST_F(BerkeliumGuidedSearchIntegrationTest, AGuideWhoseGuardNeverHoldsChangesNothing) {
    const std::string goal = "add(X, Y, " + peano(4) + "), add(Y, Z, " + peano(3) + ")";
    const std::string never = write("never.guide", "G | nobody_wrote_this(G).\nmul(A, _, _) | A = zero, A = suc(_).\n");
    EXPECT_EQ(run(k_arithmetic, goal, {never}), run(k_arithmetic, goal, {}));
}

}
