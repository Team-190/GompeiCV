#include <gtest/gtest.h>

#include <Eigen/Core>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <type_traits>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "support/value_of.hpp"

namespace gompeicv::lens {
namespace {

using Pixels = std::vector<std::optional<Eigen::Vector2d>>;
using Points = std::vector<Eigen::Vector3d>;

Intrinsics withDistortion(const auto& distortion) {
  Intrinsics intrinsics;
  intrinsics.fx = 800.0;
  intrinsics.fy = 820.0;
  intrinsics.cx = 640.0;
  intrinsics.cy = 400.0;
  intrinsics.distortion = distortion;
  return intrinsics;
}

// Every coefficient non-zero and different, so that swapping any two shows.
OpenCVDistortion fullOpenCv() {
  OpenCVDistortion d;
  d.k1 = 0.11;
  d.k2 = -0.07;
  d.p1 = 0.013;
  d.p2 = -0.017;
  d.k3 = 0.023;
  d.k4 = 0.05;
  d.k5 = -0.031;
  d.k6 = 0.019;
  d.s1 = 0.007;
  d.s2 = -0.009;
  d.s3 = 0.012;
  d.s4 = 0.015;
  d.tauX = 0.03;
  d.tauY = -0.04;
  return d;
}

FisheyeDistortion fullFisheye() {
  FisheyeDistortion d;
  d.k1 = 0.08;
  d.k2 = -0.03;
  d.k3 = 0.017;
  d.k4 = -0.005;
  return d;
}

// The models written out from docs/LENS-MODELS.md, so a wrong coefficient order in
// lens.cpp can't also be here. The point is in the camera's frame.
Eigen::Vector2d expected(const Intrinsics& in, const OpenCVDistortion& d,
                         const Eigen::Vector3d& point) {
  const double a = point.x() / point.z();
  const double b = point.y() / point.z();
  const double r2 = a * a + b * b;
  const double r4 = r2 * r2;
  const double r6 = r4 * r2;
  const double radial =
      (1 + d.k1 * r2 + d.k2 * r4 + d.k3 * r6) / (1 + d.k4 * r2 + d.k5 * r4 + d.k6 * r6);
  const Eigen::Vector3d flat(
      a * radial + 2 * d.p1 * a * b + d.p2 * (r2 + 2 * a * a) + d.s1 * r2 + d.s2 * r4,
      b * radial + d.p1 * (r2 + 2 * b * b) + 2 * d.p2 * a * b + d.s3 * r2 + d.s4 * r4, 1.0);

  Eigen::Matrix3d aboutX;
  aboutX << 1, 0, 0, 0, std::cos(d.tauX), std::sin(d.tauX), 0, -std::sin(d.tauX), std::cos(d.tauX);
  Eigen::Matrix3d aboutY;
  aboutY << std::cos(d.tauY), 0, -std::sin(d.tauY), 0, 1, 0, std::sin(d.tauY), 0, std::cos(d.tauY);
  const Eigen::Matrix3d tilt = aboutY * aboutX;
  Eigen::Matrix3d ontoSensor;
  ontoSensor << tilt(2, 2), 0, -tilt(0, 2), 0, tilt(2, 2), -tilt(1, 2), 0, 0, 1;
  const Eigen::Vector3d tilted = ontoSensor * tilt * flat;

  return {in.fx * tilted.x() / tilted.z() + in.cx, in.fy * tilted.y() / tilted.z() + in.cy};
}

Eigen::Vector2d expected(const Intrinsics& in, const FisheyeDistortion& d,
                         const Eigen::Vector3d& point) {
  const double a = point.x() / point.z();
  const double b = point.y() / point.z();
  const double r = std::hypot(a, b);
  const double t = std::atan(r);
  const double distorted = t * (1 + d.k1 * std::pow(t, 2) + d.k2 * std::pow(t, 4) +
                                d.k3 * std::pow(t, 6) + d.k4 * std::pow(t, 8));
  return {in.fx * distorted / r * a + in.cx, in.fy * distorted / r * b + in.cy};
}

void expectPixel(const std::optional<Eigen::Vector2d>& pixel, const Eigen::Vector2d& want) {
  const Eigen::Vector2d got = valueOf(pixel);
  EXPECT_NEAR(got.x(), want.x(), 1e-9);
  EXPECT_NEAR(got.y(), want.y(), 1e-9);
}

TEST(IntrinsicCount, IsFourPlusTheModelsCoefficients) {
  EXPECT_EQ(intrinsicCount(withDistortion(OpenCVDistortion{})), 18);
  EXPECT_EQ(intrinsicCount(withDistortion(FisheyeDistortion{})), 8);
}

// The rest run for both models.
template <typename Distortion>
class Projection : public testing::Test {
 protected:
  static Distortion full() {
    if constexpr (std::is_same_v<Distortion, OpenCVDistortion>) {
      return fullOpenCv();
    } else {
      return fullFisheye();
    }
  }
};
using Models = testing::Types<OpenCVDistortion, FisheyeDistortion>;
TYPED_TEST_SUITE(Projection, Models);

TYPED_TEST(Projection, UsesEveryCoefficientInItsPlace) {
  const TypeParam distortion = TestFixture::full();
  const Intrinsics intrinsics = withDistortion(distortion);
  const Points points{{0.3, 0.2, 1.0}, {-0.5, 0.4, 1.2}, {0.6, -0.7, 1.5}, {-0.1, -0.9, 2.0}};

  const Pixels pixels = project(intrinsics, BoardPose{}, points);

  ASSERT_EQ(pixels.size(), points.size());
  for (std::size_t i = 0; i < points.size(); ++i) {
    SCOPED_TRACE(i);
    expectPixel(pixels[i], expected(intrinsics, distortion, points[i]));
  }
}

TYPED_TEST(Projection, APointOnTheAxisLandsOnTheImageCenter) {
  const Pixels pixels = project(withDistortion(TypeParam{}), BoardPose{}, Points{{0.0, 0.0, 2.0}});

  ASSERT_EQ(pixels.size(), 1U);
  expectPixel(pixels[0], {640.0, 400.0});
}

TYPED_TEST(Projection, ThePoseTakesTheBoardToTheCamera) {
  const TypeParam distortion = TestFixture::full();
  const Intrinsics intrinsics = withDistortion(distortion);
  BoardPose pose;
  pose.rotation = {0.0, 0.0, std::numbers::pi / 2};  // x to y, and y to -x
  pose.translation = {0.1, -0.2, 1.5};

  const Pixels pixels = project(intrinsics, pose, Points{{0.3, 0.05, 0.25}});

  ASSERT_EQ(pixels.size(), 1U);
  expectPixel(pixels[0], expected(intrinsics, distortion, {0.1 - 0.05, -0.2 + 0.3, 1.75}));
}

TYPED_TEST(Projection, OnlyPointsInFrontOfTheCameraHaveAPixel) {
  const TypeParam distortion = TestFixture::full();
  const Intrinsics intrinsics = withDistortion(distortion);
  const Points points{{0.1, 0.1, -2.0}, {0.1, 0.1, 2.0}, {0.1, 0.1, 0.0}, {0.2, 0.1, 2.0}};

  const Pixels pixels = project(intrinsics, BoardPose{}, points);

  ASSERT_EQ(pixels.size(), points.size());
  EXPECT_FALSE(pixels[0].has_value()) << "behind";
  expectPixel(pixels[1], expected(intrinsics, distortion, points[1]));
  EXPECT_FALSE(pixels[2].has_value()) << "exactly beside";
  expectPixel(pixels[3], expected(intrinsics, distortion, points[3]));
}

// In front of the board's origin isn't the same as in front of the camera.
TYPED_TEST(Projection, DepthIsMeasuredFromTheCamera) {
  BoardPose turnedAway;
  turnedAway.rotation = {std::numbers::pi, 0.0, 0.0};
  turnedAway.translation = {0.0, 0.0, 1.0};

  const Pixels pixels =
      project(withDistortion(TypeParam{}), turnedAway, Points{{0.0, 0.0, 2.0}, {0.0, 0.0, -2.0}});

  ASSERT_EQ(pixels.size(), 2U);
  EXPECT_FALSE(pixels[0].has_value());
  EXPECT_TRUE(pixels[1].has_value());
}

TYPED_TEST(Projection, NoPointsGiveNoPixels) {
  EXPECT_TRUE(project(withDistortion(TypeParam{}), BoardPose{}, Points{}).empty());
}

}  // namespace
}  // namespace gompeicv::lens
