#include "solver/cost.hpp"

#include <gtest/gtest.h>

#include <Eigen/Core>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/solver/solver.hpp"
#include "support/board_corners.hpp"

namespace gompeicv::lens {
namespace {

constexpr ImageSize kSize{.width = 1280, .height = 800};
constexpr double kInfinity = std::numeric_limits<double>::infinity();
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

struct Camera {
  std::string name;
  Intrinsics intrinsics;
};

std::vector<Camera> cameras() {
  const auto with = [](const auto& distortion) {
    return Intrinsics{.fx = 800.0, .fy = 820.0, .cx = 650.0, .cy = 390.0, .distortion = distortion};
  };
  return {{"OpenCV", with(OpenCVDistortion{.k1 = -0.1, .k2 = 0.03, .tauY = 0.02})},
          {"Fisheye", with(FisheyeDistortion{.k1 = 0.03, .k2 = -0.01, .k4 = 0.002})}};
}

// Pictures without noise, and the camera and poses they came from.
struct Scene {
  SolverInput input;
  SolverSolution truth;
};

Scene sceneOf(const Intrinsics& camera) {
  Scene scene;
  scene.truth.intrinsics = camera;
  scene.truth.poses = tiltedPoses(camera, kSize);
  scene.input.views = viewsOf(camera, scene.truth.poses, kSize);
  return scene;
}

TEST(CornerErrors, AreProjectedLessSeenXThenY) {
  const std::vector<std::optional<Eigen::Vector2d>> projected{Eigen::Vector2d(10.0, 20.0),
                                                              Eigen::Vector2d(30.0, 40.0)};
  const std::vector<Eigen::Vector2d> seen{{9.0, 22.0}, {27.0, 44.0}};

  const auto errors = cornerErrors(projected, seen);

  ASSERT_TRUE(errors.has_value());
  EXPECT_EQ(errors.value_or(Eigen::VectorXd()), Eigen::Vector4d(1.0, -2.0, 3.0, -4.0));
}

TEST(CornerErrors, AreNothingIfACornerHasNoUsablePixel) {
  const std::vector<Eigen::Vector2d> seen{{9.0, 22.0}, {27.0, 44.0}};
  for (const std::optional<Eigen::Vector2d>& bad :
       {std::optional<Eigen::Vector2d>{}, std::optional(Eigen::Vector2d(kNaN, 0.0)),
        std::optional(Eigen::Vector2d(0.0, kInfinity))}) {
    EXPECT_FALSE(cornerErrors(std::vector{std::optional(seen[0]), bad}, seen).has_value());
  }
}

TEST(Cost, IsZeroForTheTrueCamera) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    const Scene scene = sceneOf(camera.intrinsics);
    EXPECT_NEAR(cost(scene.input, scene.truth, 0.0), 0.0, 1e-15);
  }
}

TEST(Cost, AddsUpSquaredDistancesOverThePictures) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    Scene scene = sceneOf(camera.intrinsics);
    scene.input.views.front().pixels.front() += Eigen::Vector2d(3.0, 4.0);
    scene.input.views.back().pixels.back() += Eigen::Vector2d(-1.0, 2.0);
    EXPECT_NEAR(cost(scene.input, scene.truth, 0.0), 25.0 + 5.0, 1e-9);
  }
}

TEST(Cost, AddsThePriorOnEveryCoefficient) {
  const std::vector<Camera> all = cameras();
  const Scene openCv = sceneOf(all[0].intrinsics);
  EXPECT_NEAR(cost(openCv.input, openCv.truth, 2.0), 2.0 * (0.01 + 0.0009 + 0.0004), 1e-12);
  const Scene fisheye = sceneOf(all[1].intrinsics);
  EXPECT_NEAR(cost(fisheye.input, fisheye.truth, 2.0), 2.0 * (0.0009 + 0.0001 + 0.000004), 1e-12);
}

// One corner is enough, or a step could hide its worst corners behind the camera.
TEST(Cost, IsInfiniteIfACornerIsBehindTheCamera) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    Scene scene = sceneOf(camera.intrinsics);
    scene.truth.poses[3] = {.rotation = Eigen::Vector3d::Zero(), .translation = {0.0, 0.0, 0.5}};
    ASSERT_LT(cost(scene.input, scene.truth, 0.0), kInfinity);

    scene.input.views[3].points.front() = {0.0, 0.0, -1.0};
    EXPECT_EQ(cost(scene.input, scene.truth, 0.0), kInfinity);
  }
}

// Not NaN: every comparison with one is false, so the loop could take the step.
TEST(Cost, IsInfiniteIfTheCameraIsNotFinite) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    Scene scene = sceneOf(camera.intrinsics);
    scene.truth.intrinsics.fx = kNaN;
    EXPECT_EQ(cost(scene.input, scene.truth, 1.0), kInfinity);
  }
}

}  // namespace
}  // namespace gompeicv::lens
