#include "gompeicv/solver/frames.hpp"

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <array>
#include <cstddef>
#include <numbers>

namespace gompeicv::solver {
namespace {

constexpr double kPi = std::numbers::pi;

using Corners = std::array<Eigen::Vector3d, 4>;

void expectNear(const Eigen::Vector3d& actual, const Eigen::Vector3d& expected) {
  EXPECT_NEAR((actual - expected).norm(), 0.0, 1e-12)
      << actual.transpose() << " instead of " << expected.transpose();
}

void expectCorners(const Corners& actual, const Corners& expected) {
  for (std::size_t i = 0; i < expected.size(); ++i) {
    SCOPED_TRACE(i);
    expectNear(actual[i], expected[i]);
  }
}

TEST(CameraFrames, TurnsEachOpenCvAxisIntoWpilibs) {
  const Eigen::Isometry3d wpilibFromOpenCv = wpilibCameraFromOpenCvCamera();
  // OpenCV's x is right, which is WPILib's -y.
  expectNear(wpilibFromOpenCv * Eigen::Vector3d(1, 0, 0), {0, -1, 0});
  // OpenCV's y is down, which is WPILib's -z.
  expectNear(wpilibFromOpenCv * Eigen::Vector3d(0, 1, 0), {0, 0, -1});
  // OpenCV's z is out of the lens, which is WPILib's x.
  expectNear(wpilibFromOpenCv * Eigen::Vector3d(0, 0, 1), {1, 0, 0});
}

TEST(CameraFrames, KeepsTheLensWhereItIs) {
  expectNear(wpilibCameraFromOpenCvCamera() * Eigen::Vector3d::Zero(), {0, 0, 0});
}

TEST(CameraFrames, IsARotationAndNotAMirror) {
  EXPECT_NEAR(wpilibCameraFromOpenCvCamera().linear().determinant(), 1.0, 1e-12);
}

TEST(CameraFrames, GoesThereAndBack) {
  const Eigen::Vector3d point(0.3, -0.2, 4.0);
  const Eigen::Isometry3d wpilibFromOpenCv = wpilibCameraFromOpenCvCamera();
  expectNear(wpilibFromOpenCv.inverse() * (wpilibFromOpenCv * point), point);
}

TEST(TagCorners, AreRightForATagFacingAlongX) {
  Eigen::Isometry3d fieldFromTag = Eigen::Isometry3d::Identity();
  fieldFromTag.translation() = Eigen::Vector3d(1, 2, 3);
  // Seen from in front, looking along -x, the field's y is to the right.
  expectCorners(tagCorners(fieldFromTag, 0.2),
                {{{1, 1.9, 3.1}, {1, 2.1, 3.1}, {1, 2.1, 2.9}, {1, 1.9, 2.9}}});
}

TEST(TagCorners, AreRightForATagFacingAlongY) {
  Eigen::Isometry3d fieldFromTag = Eigen::Isometry3d::Identity();
  fieldFromTag.translation() = Eigen::Vector3d(1, 2, 3);
  fieldFromTag.rotate(Eigen::AngleAxisd(kPi / 2, Eigen::Vector3d::UnitZ()));
  // Seen from in front, looking along -y, the field's x is to the left.
  expectCorners(tagCorners(fieldFromTag, 0.2),
                {{{1.1, 2, 3.1}, {0.9, 2, 3.1}, {0.9, 2, 2.9}, {1.1, 2, 2.9}}});
}

TEST(TagCorners, AreRightForATagLyingOnItsBack) {
  Eigen::Isometry3d fieldFromTag = Eigen::Isometry3d::Identity();
  fieldFromTag.translation() = Eigen::Vector3d(1, 2, 3);
  fieldFromTag.rotate(Eigen::AngleAxisd(-kPi / 2, Eigen::Vector3d::UnitY()));
  // It faces up, and its top edge is towards the field's -x.
  expectCorners(tagCorners(fieldFromTag, 0.2),
                {{{0.9, 1.9, 3}, {0.9, 2.1, 3}, {1.1, 2.1, 3}, {1.1, 1.9, 3}}});
}

TEST(TagCorners, AreRightForATiltedTag) {
  Eigen::Isometry3d fieldFromTag = Eigen::Isometry3d::Identity();
  // Tipped 3-4-5, so that it faces partly up: its x axis is (0.8, 0, 0.6) and its z axis
  // (-0.6, 0, 0.8).
  fieldFromTag.linear() << 0.8, 0, -0.6,  //
      0, 1, 0,                            //
      0.6, 0, 0.8;
  expectCorners(tagCorners(fieldFromTag, 2.0),
                {{{-0.6, -1, 0.8}, {-0.6, 1, 0.8}, {0.6, 1, -0.8}, {0.6, -1, -0.8}}});
}

}  // namespace
}  // namespace gompeicv::solver
