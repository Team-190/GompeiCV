#include "gompeisolve/version.hpp"

#include <gtest/gtest.h>

namespace gompeisolve {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEISOLVE_VERSION); }

}  // namespace
}  // namespace gompeisolve
