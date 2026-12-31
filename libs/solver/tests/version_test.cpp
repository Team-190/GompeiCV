#include "gompeicv/solver/version.hpp"

#include <gtest/gtest.h>

namespace gompeicv::solver {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEICV_VERSION); }

}  // namespace
}  // namespace gompeicv::solver
