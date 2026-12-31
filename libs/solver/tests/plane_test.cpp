#include "frame/plane.hpp"

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <cmath>
#include <numbers>
#include <vector>

namespace gompeicv::solver {
namespace {

constexpr double kPi = std::numbers::pi;

// A 2 by 1 rectangle, 3 m in front of a camera at the origin and level with it. The points'
// field frame is the camera's, so x is to the image's right and y is down it.
const std::vector<Eigen::Vector3d> kRectangle{
    {-1, -0.5, 3}, {1, -0.5, 3}, {1, 0.5, 3}, {-1, 0.5, 3}};

std::vector<Eigen::Vector2d> directionsTo(const std::vector<Eigen::Vector3d>& points) {
  std::vector<Eigen::Vector2d> directions;
  directions.reserve(points.size());
  for (const Eigen::Vector3d& point : points) {
    directions.emplace_back(point.hnormalized());
  }
  return directions;
}

TEST(PointsFrame, HasItsAxesAlongTheSpreadOfThePoints) {
  const PointsFrame frame = frameOf(kRectangle);
  const Eigen::Matrix3d axes = frame.fieldFromPoints.linear();
  EXPECT_NEAR((frame.fieldFromPoints.translation() - Eigen::Vector3d(0, 0, 3)).norm(), 0.0, 1e-12);
  EXPECT_NEAR(std::abs(axes(0, 0)), 1.0, 1e-12);
  EXPECT_NEAR(std::abs(axes(1, 1)), 1.0, 1e-12);
  EXPECT_NEAR(std::abs(axes(2, 2)), 1.0, 1e-12);
  EXPECT_NEAR(axes.determinant(), 1.0, 1e-12);
}

TEST(PointsFrame, AllowsPointsACentimetreOffThePlane) {
  EXPECT_TRUE(frameOf(kRectangle).coplanar);
  // Moving one corner by d puts all four d/4 off the best plane.
  std::vector<Eigen::Vector3d> points = kRectangle;
  points[0].z() += 0.036;
  EXPECT_TRUE(frameOf(points).coplanar);
  points[0].z() += 0.008;
  EXPECT_FALSE(frameOf(points).coplanar);
}

TEST(TurnedForIppe, FacesAwayFromTheCameraWhateverItStartsFrom) {
  Eigen::Isometry3d start = Eigen::Isometry3d::Identity();
  start.translation() = Eigen::Vector3d(0, 0, 3);
  for (const double tip : {0.0, kPi}) {
    for (const double turn : {0.0, 0.8, kPi / 2, 2.5, kPi, -1.0}) {
      Eigen::Isometry3d fieldFromPlane = start;
      fieldFromPlane.rotate(Eigen::AngleAxisd(tip, Eigen::Vector3d::UnitX()));
      fieldFromPlane.rotate(Eigen::AngleAxisd(turn, Eigen::Vector3d::UnitZ()));

      const Eigen::Isometry3d turned =
          turnedForIppe(fieldFromPlane, kRectangle, directionsTo(kRectangle));

      // Half a radian from the image's axes, with the plane and its origin unchanged.
      const Eigen::Matrix3d expected =
          Eigen::AngleAxisd(0.5, Eigen::Vector3d::UnitZ()).toRotationMatrix();
      EXPECT_NEAR((turned.linear() - expected).norm(), 0.0, 1e-9) << "tip " << tip << ", " << turn;
      EXPECT_NEAR((turned.translation() - start.translation()).norm(), 0.0, 1e-12);
    }
  }
}

}  // namespace
}  // namespace gompeicv::solver
