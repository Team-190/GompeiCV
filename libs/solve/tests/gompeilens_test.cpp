// GompeiLens tests its own maths. This checks that the pinned version links and
// runs here, on every platform, before a solver depends on it.
#include <gtest/gtest.h>

#include <Eigen/Core>
#include <array>
#include <optional>
#include <vector>

#include "gompeilens/lens/lens.hpp"

namespace gompeisolve {
namespace {

TEST(GompeiLens, ProjectsAPointWorkedOutByHand) {
  const gompeilens::Intrinsics intrinsics{
      .fx = 600.0, .fy = 500.0, .cx = 320.0, .cy = 240.0, .distortion = {}};
  // 2 m ahead, 0.5 m right and 0.2 m down.
  const std::array<Eigen::Vector3d, 1> points{Eigen::Vector3d{0.5, 0.2, 2.0}};

  const std::vector<std::optional<Eigen::Vector2d>> pixels =
      gompeilens::project(intrinsics, gompeilens::BoardPose{}, points);

  ASSERT_EQ(pixels.size(), 1U);
  // No pixel at all would give (0, 0), which fails below.
  const Eigen::Vector2d pixel = pixels[0].value_or(Eigen::Vector2d::Zero());
  EXPECT_NEAR(pixel.x(), 320.0 + (600.0 * 0.25), 1e-9);
  EXPECT_NEAR(pixel.y(), 240.0 + (500.0 * 0.1), 1e-9);
}

}  // namespace
}  // namespace gompeisolve
