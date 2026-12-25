#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/print_trim_progress.hpp"

using ::testing::HasSubstr;
using ::testing::IsEmpty;
using ::testing::NiceMock;
using ::testing::Not;
using ::testing::Return;

namespace {

using dur = std::chrono::steady_clock::duration;

struct MockRuntime {
    MOCK_METHOD(size_t, resolution_depth, (), (const));
    MOCK_METHOD(size_t, decision_depth, (), (const));
    MOCK_METHOD(dbuct_pns_trim_totals, trim_totals, (), (const));
};

struct MockGetTimeSinceStart {
    using duration = dur;
    MOCK_METHOD(duration, time_since_start, (), (const));
};

// Stdout is a pipe while a test runs, so print() takes its non-terminal branch, and std::cout is captured.
struct PrintTrimProgressTest : public ::testing::Test {
    PrintTrimProgressTest()
        : saved_stdout_fd(dup(STDOUT_FILENO))
        , pipe_fds{-1, -1}
        , captured()
        , old_out(nullptr) {
        EXPECT_EQ(pipe(pipe_fds), 0);
        dup2(pipe_fds[1], STDOUT_FILENO);
        old_out = std::cout.rdbuf(captured.rdbuf());
        ON_CALL(runtime, resolution_depth()).WillByDefault(Return(0));
        ON_CALL(runtime, decision_depth()).WillByDefault(Return(0));
        ON_CALL(runtime, trim_totals())
            .WillByDefault(Return(dbuct_pns_trim_totals{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0}));
        ON_CALL(time_since_start, time_since_start()).WillByDefault(Return(dur::zero()));
        progress.set_runtime(runtime);
    }

    ~PrintTrimProgressTest() {
        std::cout.rdbuf(old_out);
        dup2(saved_stdout_fd, STDOUT_FILENO);
        close(saved_stdout_fd);
        close(pipe_fds[0]);
        close(pipe_fds[1]);
    }

    int saved_stdout_fd;
    int pipe_fds[2];
    std::ostringstream captured;
    std::streambuf* old_out;
    NiceMock<MockRuntime> runtime;
    NiceMock<MockGetTimeSinceStart> time_since_start;
    print_trim_progress<NiceMock<MockRuntime>, NiceMock<MockGetTimeSinceStart>> progress{time_since_start};
};

}

TEST_F(PrintTrimProgressTest, ALineShowsTheFieldsOfAPlainProgressLine) {
    EXPECT_CALL(time_since_start, time_since_start())
        .WillOnce(Return(dur::zero()))
        .WillOnce(Return(std::chrono::milliseconds{1234}));
    progress.set_runtime(runtime);
    progress.on_sim();
    progress.print();
    const std::string out = captured.str();
    EXPECT_THAT(out, HasSubstr("1 sims"));
    EXPECT_THAT(out, HasSubstr("res "));
    EXPECT_THAT(out, HasSubstr("dec "));
    EXPECT_THAT(out, HasSubstr("sims/s"));
    EXPECT_THAT(out, HasSubstr("res/s"));
    EXPECT_THAT(out, HasSubstr("TSS: 1.2s"));
}

TEST_F(PrintTrimProgressTest, ALineShowsWhatTrimmingErasedSinceThePreviousLine) {
    EXPECT_CALL(runtime, trim_totals())
        .WillOnce(Return(dbuct_pns_trim_totals{.nogoods = 3, .path_nodes = 40, .tree_nodes = 7}))
        .WillOnce(Return(dbuct_pns_trim_totals{.nogoods = 5, .path_nodes = 100, .tree_nodes = 9}));
    progress.on_sim();
    progress.print();
    progress.on_sim();
    progress.print();
    const std::string out = captured.str();
    EXPECT_THAT(out, HasSubstr("trims 3 (40 paths, 7 tree nodes)"));
    EXPECT_THAT(out, HasSubstr("trims 2 (60 paths, 2 tree nodes)"));
}

TEST_F(PrintTrimProgressTest, NothingIsPrintedWithoutASimSinceThePreviousLine) {
    progress.on_sim();
    progress.print();
    const std::string after_first = captured.str();
    progress.print();
    EXPECT_EQ(captured.str(), after_first);
}

TEST_F(PrintTrimProgressTest, FinishingWithNoOpenLinePrintsNothing) {
    progress.finish_line();
    EXPECT_THAT(captured.str(), IsEmpty());
}

TEST_F(PrintTrimProgressTest, FinishingAnOpenLineEndsIt) {
    progress.on_sim();
    progress.print();
    progress.finish_line();
    EXPECT_EQ(captured.str().back(), '\n');
    EXPECT_THAT(captured.str(), Not(IsEmpty()));
}
