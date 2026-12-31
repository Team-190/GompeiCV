#include "gompeicv/lens/version.hpp"

#include <gtest/gtest.h>

namespace gompeicv::lens {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEICV_VERSION); }

}  // namespace
}  // namespace gompeicv::lens
