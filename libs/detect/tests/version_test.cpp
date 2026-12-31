#include "gompeidetect/version.hpp"

#include <gtest/gtest.h>

namespace gompeidetect {
namespace {

TEST(Version, IsTheProjectVersion) { EXPECT_EQ(version(), GOMPEIDETECT_VERSION); }

}  // namespace
}  // namespace gompeidetect
