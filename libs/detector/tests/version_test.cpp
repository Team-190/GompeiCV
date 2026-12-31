#include "gompeicv/detector/version.hpp"

#include <gtest/gtest.h>

namespace gompeicv::detector {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEICV_VERSION); }

}  // namespace
}  // namespace gompeicv::detector
