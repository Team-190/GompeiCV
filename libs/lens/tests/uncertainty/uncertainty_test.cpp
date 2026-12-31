#include "gompeicv/lens/uncertainty/uncertainty.hpp"

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/solver/opencv_solver.hpp"
#include "gompeicv/lens/solver/solver.hpp"
#include "support/board_corners.hpp"

namespace gompeicv::lens {
namespace {

constexpr ImageSize kSize{.width = 1280, .height = 800};

Intrinsics openCvCamera() {
  return {.fx = 800.0,
          .fy = 820.0,
          .cx = 650.0,
          .cy = 390.0,
          .distortion = OpenCVDistortion{.k1 = -0.1, .k2 = 0.03}};
}

Intrinsics fisheyeCamera() {
  return {.fx = 600.0,
          .fy = 610.0,
          .cx = 650.0,
          .cy = 390.0,
          .distortion = FisheyeDistortion{.k1 = 0.03, .k2 = -0.01, .k3 = 0.004, .k4 = -0.001}};
}

// Noisy pictures, and the true camera and poses as their solution. Using the truth keeps the
// intrinsics fixed, and needs no fit.
struct Calibration {
  SolverInput input;
  SolverSolution solution;
};

Calibration calibrationOf(const Intrinsics& camera, const LensModel model, const std::size_t views,
                          const double noise, const std::uint32_t seed) {
  Calibration calibration;
  calibration.solution.intrinsics = camera;
  calibration.solution.poses = tiltedPoses(camera, kSize);
  calibration.solution.poses.resize(views);
  calibration.input.views = viewsOf(camera, calibration.solution.poses, kSize);
  addNoise(calibration.input.views, noise, seed);
  calibration.input.width = kSize.width;
  calibration.input.height = kSize.height;
  calibration.input.lensModel = model;
  return calibration;
}

// The uncertainty, or a failed test and NaNs if there isn't one.
Uncertainty uncertaintyOf(const Calibration& calibration) {
  const auto result = uncertainty(calibration.input, calibration.solution);
  if (!result.has_value()) {
    ADD_FAILURE() << "no uncertainty";
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    return {.cornerNoise = kNaN,
            .covariance = Eigen::MatrixXd::Constant(4, 4, kNaN),
            .expectedMappingError = kNaN};
  }
  return *result;
}

TEST(Uncertainty, FindsTheCornerNoise) {
  const auto result = uncertaintyOf(calibrationOf(openCvCamera(), LensModel::Radial2, 20, 0.2, 1));
  EXPECT_NEAR(result.cornerNoise, 0.2, 0.01);
}

TEST(Uncertainty, CoversOnlyTheParametersTheFitCanChange) {
  struct Model {
    LensModel model;
    Eigen::Index parameters;
  };
  for (const auto& [model, parameters] :
       {Model{.model = LensModel::Radial2, .parameters = 6},
        Model{.model = LensModel::Radial2Tangential, .parameters = 8},
        Model{.model = LensModel::Radial3Tangential, .parameters = 9},
        Model{.model = LensModel::Rational, .parameters = 12},
        Model{.model = LensModel::RationalThinPrism, .parameters = 16},
        Model{.model = LensModel::Full, .parameters = 18},
        Model{.model = LensModel::Fisheye, .parameters = 8}}) {
    SCOPED_TRACE(parameters);
    const auto camera = model == LensModel::Fisheye ? fisheyeCamera() : openCvCamera();

    const auto result = uncertaintyOf(calibrationOf(camera, model, 20, 0.2, 1));

    ASSERT_EQ(result.covariance.rows(), parameters);
    ASSERT_EQ(result.covariance.cols(), parameters);
    EXPECT_TRUE(result.covariance.allFinite());
    EXPECT_TRUE(result.covariance.isApprox(result.covariance.transpose(), 1e-6));
    EXPECT_GT(result.covariance.diagonal().minCoeff(), 0.0);
    EXPECT_TRUE(std::isfinite(result.expectedMappingError));
    EXPECT_GT(result.expectedMappingError, 0.0);
  }
}

// The same noise twice as big. Both are variances, so they grow four times.
TEST(Uncertainty, GrowsWithTheSquareOfTheNoise) {
  const auto small = uncertaintyOf(calibrationOf(openCvCamera(), LensModel::Radial2, 20, 0.1, 1));
  const auto large = uncertaintyOf(calibrationOf(openCvCamera(), LensModel::Radial2, 20, 0.2, 1));

  EXPECT_NEAR(large.cornerNoise / small.cornerNoise, 2.0, 1e-3);
  EXPECT_NEAR(large.expectedMappingError / small.expectedMappingError, 4.0, 0.01);
  EXPECT_NEAR(large.covariance(0, 0) / small.covariance(0, 0), 4.0, 0.01);
}

// Each set's noise comes out slightly different, so it's divided out.
TEST(Uncertainty, MorePicturesNeverRaiseTheExpectedError) {
  for (const auto model : {LensModel::Radial2, LensModel::Fisheye}) {
    const auto camera = model == LensModel::Fisheye ? fisheyeCamera() : openCvCamera();
    double previous = std::numeric_limits<double>::infinity();
    for (std::size_t views = 3; views <= 20; ++views) {
      SCOPED_TRACE(views);
      const auto result = uncertaintyOf(calibrationOf(camera, model, views, 0.2, 1));
      const double perNoise = result.expectedMappingError / std::pow(result.cornerNoise, 2);
      // The prior isn't divided by the noise, so allow for its small part.
      EXPECT_LT(perNoise, previous * 1.001);
      previous = perNoise;
    }
  }
}

TEST(Uncertainty, NeedsMoreNumbersThanTheFitHas) {
  // Two pictures and Radial2 have 18 unknowns, and each corner gives two numbers.
  Calibration calibration = calibrationOf(openCvCamera(), LensModel::Radial2, 2, 0.2, 1);
  const auto keep = [&calibration](const std::size_t view, const std::size_t corners) {
    calibration.input.views[view].points.resize(corners);
    calibration.input.views[view].pixels.resize(corners);
  };

  keep(0, 4);
  keep(1, 4);
  EXPECT_FALSE(uncertainty(calibration.input, calibration.solution).has_value());
  calibration = calibrationOf(openCvCamera(), LensModel::Radial2, 2, 0.2, 1);
  keep(0, 5);
  keep(1, 4);
  EXPECT_FALSE(uncertainty(calibration.input, calibration.solution).has_value());
}

// It has no pixel to compare with, so it can't say anything about the fit.
TEST(Uncertainty, LeavesOutCornersBehindTheCamera) {
  Calibration calibration = calibrationOf(openCvCamera(), LensModel::Radial2, 5, 0.2, 1);
  const auto without = uncertaintyOf(calibration);

  const BoardPose& pose = calibration.solution.poses[0];
  const Eigen::AngleAxisd rotation(pose.rotation.norm(), pose.rotation.normalized());
  const Eigen::Vector3d behind(0.0, 0.0, -1.0);
  calibration.input.views[0].points.emplace_back(rotation.inverse() * (behind - pose.translation));
  calibration.input.views[0].pixels.emplace_back(100.0, 100.0);
  const auto with = uncertaintyOf(calibration);

  EXPECT_DOUBLE_EQ(with.cornerNoise, without.cornerNoise);
  EXPECT_NEAR(with.expectedMappingError / without.expectedMappingError, 1.0, 1e-6);
}

// An expected error of zero would look like a perfect calibration.
TEST(Uncertainty, GivesNothingForABrokenSolution) {
  for (const auto& [camera, model] : {std::pair{openCvCamera(), LensModel::Radial2},
                                      std::pair{fisheyeCamera(), LensModel::Fisheye}}) {
    Calibration calibration = calibrationOf(camera, model, 5, 0.2, 1);
    calibration.solution.intrinsics.fx = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(uncertainty(calibration.input, calibration.solution).has_value());
  }
}

// The same factor above and below the line cancels, so this matches every corner just as well
// as the camera without it. But it's zero inside the picture, where the model divides by it.
TEST(Uncertainty, GivesNothingIfTheModelDividesByZeroInThePicture) {
  Intrinsics camera = openCvCamera();
  camera.distortion = OpenCVDistortion{};
  Calibration calibration = calibrationOf(camera, LensModel::Rational, 20, 0.2, 1);
  ASSERT_TRUE(uncertainty(calibration.input, calibration.solution).has_value());

  // 1 - 2 r^2. The picture's corners are at an r^2 of about 0.9.
  calibration.solution.intrinsics.distortion = OpenCVDistortion{.k1 = -2.0, .k4 = -2.0};
  EXPECT_FALSE(uncertainty(calibration.input, calibration.solution).has_value());
}

// This much barrel distortion folds back before it gets to the picture's corners.
TEST(Uncertainty, GivesNothingIfTheModelStopsShortOfThePicturesCorners) {
  Calibration calibration = calibrationOf(openCvCamera(), LensModel::Radial2, 20, 0.2, 1);
  calibration.solution.intrinsics.distortion = OpenCVDistortion{.k1 = -0.5};
  EXPECT_FALSE(uncertainty(calibration.input, calibration.solution).has_value());
}

// A fisheye lens's circle can be smaller than the picture.
TEST(Uncertainty, AllowsFisheyePixelsThatSeeNothing) {
  Calibration calibration = calibrationOf(fisheyeCamera(), LensModel::Fisheye, 20, 0.2, 1);
  calibration.solution.intrinsics.fx = 300.0;
  calibration.solution.intrinsics.fy = 300.0;
  const auto corner =
      unproject(calibration.solution.intrinsics, std::vector{Eigen::Vector2d(0, 0)});
  ASSERT_FALSE(corner.front().has_value());

  EXPECT_TRUE(std::isfinite(uncertaintyOf(calibration).expectedMappingError));
}

// The real test of the formulas: fit many sets of noise, and compare the expected errors
// with the true ones. The models are separate tests so that they can run at the same time.
struct Simulation {
  std::string name;
  LensModel model;
  Intrinsics camera;
  std::uint32_t seeds;
  double tolerance;
};

// A lens that needs the rational model's big coefficients.
Intrinsics rationalCamera(const LensModel model) {
  OpenCVDistortion distortion{.k1 = 0.9,
                              .k2 = 0.25,
                              .p1 = 0.002,
                              .p2 = -0.003,
                              .k3 = 0.01,
                              .k4 = 1.2,
                              .k5 = 0.5,
                              .k6 = 0.03};
  if (model != LensModel::Rational) {
    distortion.s1 = 0.004;
    distortion.s2 = -0.002;
    distortion.s3 = -0.003;
    distortion.s4 = 0.001;
  }
  if (model == LensModel::Full) {
    distortion.tauX = 0.02;
    distortion.tauY = -0.03;
  }
  return {.fx = 800.0, .fy = 820.0, .cx = 650.0, .cy = 390.0, .distortion = distortion};
}

class UncertaintySimulation : public testing::TestWithParam<Simulation> {};

TEST_P(UncertaintySimulation, AgreesWithTheTrueErrors) {
  constexpr std::size_t kViews = 8;
  const Simulation& simulation = GetParam();
  const auto allPoses = tiltedPoses(simulation.camera, kSize);
  // Spread over the picture. The first 8 are all in its top half.
  std::vector<BoardPose> poses;
  poses.reserve(kViews);
  for (std::size_t i = 0; i < kViews; ++i) {
    poses.push_back(allPoses[i * allPoses.size() / kViews]);
  }
  const auto cleanViews = viewsOf(simulation.camera, poses, kSize);

  int used = 0;
  double trueSquares = 0.0;
  double expectedSquares = 0.0;
  double focalSquares = 0.0;
  double focalVariances = 0.0;
  for (std::uint32_t seed = 1; seed <= simulation.seeds; ++seed) {
    SCOPED_TRACE(seed);
    SolverInput input{.views = cleanViews,
                      .width = kSize.width,
                      .height = kSize.height,
                      .lensModel = simulation.model,
                      .initialGuess = std::nullopt};
    addNoise(input.views, 0.2, seed);
    const auto fit = OpenCVSolver{}.solve(input);
    const auto* solution = std::get_if<SolverSolution>(&fit);
    ASSERT_NE(solution, nullptr) << "no solution";

    // The rational models sometimes break down inside the picture, and then there's nothing
    // to compare.
    if (const auto result = uncertainty(input, *solution); result.has_value()) {
      ++used;
      trueSquares += std::pow(mappingError(simulation.camera, solution->intrinsics, kSize), 2);
      expectedSquares += result->expectedMappingError;
      focalSquares += std::pow(solution->intrinsics.fx - simulation.camera.fx, 2);
      focalVariances += result->covariance(0, 0);
    }
  }
  EXPECT_GE(2 * used, static_cast<int>(simulation.seeds));
  // Close enough to catch dividing by 2N instead of N, which gives 0.71.
  EXPECT_NEAR(std::sqrt(expectedSquares / trueSquares), 1.0, simulation.tolerance);
  EXPECT_NEAR(std::sqrt(focalVariances / focalSquares), 1.0, simulation.tolerance + 0.05);
}

INSTANTIATE_TEST_SUITE_P(
    Models, UncertaintySimulation,
    testing::Values(Simulation{.name = "Radial2",
                               .model = LensModel::Radial2,
                               .camera = openCvCamera(),
                               .seeds = 200,
                               .tolerance = 0.15},
                    Simulation{.name = "Fisheye",
                               .model = LensModel::Fisheye,
                               .camera = fisheyeCamera(),
                               .seeds = 200,
                               .tolerance = 0.15},
                    // Slower fits, so fewer of them and a wider tolerance.
                    Simulation{.name = "Rational",
                               .model = LensModel::Rational,
                               .camera = rationalCamera(LensModel::Rational),
                               .seeds = 40,
                               .tolerance = 0.25},
                    Simulation{.name = "RationalThinPrism",
                               .model = LensModel::RationalThinPrism,
                               .camera = rationalCamera(LensModel::RationalThinPrism),
                               .seeds = 40,
                               .tolerance = 0.25},
                    Simulation{.name = "Full",
                               .model = LensModel::Full,
                               .camera = rationalCamera(LensModel::Full),
                               .seeds = 40,
                               .tolerance = 0.25}),
    [](const testing::TestParamInfo<Simulation>& simulation) { return simulation.param.name; });

}  // namespace
}  // namespace gompeicv::lens
