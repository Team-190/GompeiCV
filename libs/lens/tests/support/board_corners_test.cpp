#include "support/board_corners.hpp"

#include <gtest/gtest.h>

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <cmath>
#include <cstddef>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/solver/solver.hpp"
#include "support/value_of.hpp"

// The fit tests are only as good as their data, so this checks the data.
namespace gompeicv::lens {
namespace {

constexpr ImageSize kSize{.width = 1280, .height = 800};

Intrinsics camera() {
  return {.fx = 800.0,
          .fy = 820.0,
          .cx = 650.0,
          .cy = 390.0,
          .distortion = OpenCVDistortion{.k1 = -0.1, .k2 = 0.02}};
}

TEST(BoardCorners, ViewsHoldWhatTheCameraSees) {
  const std::vector<BoardPose> poses = tiltedPoses(camera(), kSize);
  const std::vector<BoardView> views = viewsOf(camera(), poses, kSize);

  ASSERT_EQ(views.size(), poses.size());
  for (std::size_t i = 0; i < views.size(); ++i) {
    SCOPED_TRACE(i);
    ASSERT_EQ(views[i].points.size(), views[i].pixels.size());
    EXPECT_GE(views[i].points.size(), 15U);
    const auto again = project(camera(), poses[i], views[i].points);
    for (std::size_t corner = 0; corner < again.size(); ++corner) {
      EXPECT_EQ(valueOf(again[corner]), views[i].pixels[corner]);
    }
  }
}

TEST(BoardCorners, OnlyCornersInsideThePictureAreKept) {
  BoardPose halfOut;
  halfOut.translation = {-0.4, 0.0, 0.5};  // the board's middle is on the left edge

  const std::vector<BoardView> views = viewsOf(camera(), std::vector{halfOut}, kSize);

  ASSERT_EQ(views.size(), 1U);
  EXPECT_GT(views[0].pixels.size(), 0U);
  EXPECT_LT(views[0].pixels.size(), boardCorners().size());
  for (const Eigen::Vector2d& pixel : views[0].pixels) {
    EXPECT_GE(pixel.x(), -0.5);
  }
}

// Corners near all four edges, where distortion is largest.
TEST(BoardCorners, TiltedPosesCoverThePicture) {
  Eigen::AlignedBox2d seen;
  for (const BoardView& view : viewsOf(camera(), tiltedPoses(camera(), kSize), kSize)) {
    for (const Eigen::Vector2d& pixel : view.pixels) {
      seen.extend(pixel);
    }
  }
  EXPECT_LT(seen.min().x(), 40.0);
  EXPECT_LT(seen.min().y(), 40.0);
  EXPECT_GT(seen.max().x(), kSize.width - 40.0);
  EXPECT_GT(seen.max().y(), kSize.height - 40.0);
}

TEST(BoardCorners, NoiseHasTheRightSizeAndRepeats) {
  const std::vector<BoardView> clean = viewsOf(camera(), tiltedPoses(camera(), kSize), kSize);
  std::vector<BoardView> noisy = clean;
  std::vector<BoardView> sameSeed = clean;
  std::vector<BoardView> otherSeed = clean;
  addNoise(noisy, 0.2, 1);
  addNoise(sameSeed, 0.2, 1);
  addNoise(otherSeed, 0.2, 2);

  Eigen::Vector2d sum = Eigen::Vector2d::Zero();
  Eigen::Vector2d squares = Eigen::Vector2d::Zero();
  double count = 0;
  for (std::size_t i = 0; i < clean.size(); ++i) {
    EXPECT_EQ(noisy[i].pixels, sameSeed[i].pixels);
    EXPECT_NE(noisy[i].pixels, otherSeed[i].pixels);
    for (std::size_t corner = 0; corner < clean[i].pixels.size(); ++corner) {
      const Eigen::Vector2d noise = noisy[i].pixels[corner] - clean[i].pixels[corner];
      sum += noise;
      squares += noise.cwiseAbs2();
      ++count;
    }
  }
  EXPECT_NEAR(sum.x() / count, 0.0, 0.03);
  EXPECT_NEAR(sum.y() / count, 0.0, 0.03);
  EXPECT_NEAR(std::sqrt(squares.x() / count), 0.2, 0.02);
  EXPECT_NEAR(std::sqrt(squares.y() / count), 0.2, 0.02);
}

TEST(MappingError, IsZeroForTheSameCamera) {
  EXPECT_NEAR(mappingError(camera(), camera(), kSize), 0.0, 1e-5);
}

// 1% more focal length moves a pixel by 1% of its distance from the center.
TEST(MappingError, MeasuresAWrongFocalLength) {
  const Intrinsics truth{
      .fx = 800.0, .fy = 800.0, .cx = 639.5, .cy = 399.5, .distortion = OpenCVDistortion{}};
  Intrinsics estimate = truth;
  estimate.fx *= 1.01;
  estimate.fy *= 1.01;

  // The grid's RMS distance from the center: 17 across and 11 down.
  const double across = 639.5 * std::sqrt((17.0 + 1) / (3 * (17.0 - 1)));
  const double down = 399.5 * std::sqrt((11.0 + 1) / (3 * (11.0 - 1)));
  EXPECT_NEAR(mappingError(truth, estimate, kSize), 0.01 * std::hypot(across, down), 1e-3);
}

// A shifted image center is mostly the same as turning the camera.
TEST(MappingError, TakesOutTheRotation) {
  Intrinsics estimate = camera();
  estimate.cx += 5.0;

  const double error = mappingError(camera(), estimate, kSize);

  EXPECT_GT(error, 0.1);
  EXPECT_LT(error, 2.5);
}

}  // namespace
}  // namespace gompeicv::lens
