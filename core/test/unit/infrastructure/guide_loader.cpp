// The libraries loaded here are built from core/test_guides/ along with this test binary.

#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_loader.hpp"

using ::testing::HasSubstr;
using ::testing::Property;
using ::testing::Throws;

namespace {

struct GuideLoaderTest : public ::testing::Test {
    solver_view view{};
    guide_loader loader;
};

}

TEST_F(GuideLoaderTest, TheLibrarysGuideCanBeCalled) {
    const guide_definition& definition = loader.load("build/test_guides/silent.so");
    EXPECT_EQ(definition.version, k_guide_version);
    void* guide = definition.create();
    EXPECT_EQ(definition.try_choose_goal(guide, view), std::nullopt);
    definition.destroy(guide);
}

TEST_F(GuideLoaderTest, AMissingFileIsRefused) {
    EXPECT_THAT([&] { loader.load("build/test_guides/missing.so"); },
                Throws<std::runtime_error>(Property(&std::runtime_error::what, HasSubstr("cannot open guide"))));
}

TEST_F(GuideLoaderTest, ALibraryThatIsNoGuideIsRefused) {
    EXPECT_THAT([&] { loader.load("build/test_guides/not_a_guide.so"); },
                Throws<std::runtime_error>(Property(&std::runtime_error::what, HasSubstr("is not a guide"))));
}

TEST_F(GuideLoaderTest, AGuideBuiltForAnotherVersionIsRefused) {
    EXPECT_THAT([&] { loader.load("build/test_guides/other_version.so"); },
                Throws<std::runtime_error>(Property(&std::runtime_error::what, HasSubstr("rebuild the guide"))));
}
