#include "gompeilens/version.hpp"

#include <gtest/gtest.h>

namespace gompeilens {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEILENS_VERSION); }

}  // namespace
}  // namespace gompeilens
