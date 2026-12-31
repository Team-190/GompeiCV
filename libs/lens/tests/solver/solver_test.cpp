#include "gompeicv/lens/solver/solver.hpp"

#include <gtest/gtest.h>

#include <Eigen/Core>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/solver/opencv_solver.hpp"
#include "support/board_corners.hpp"
#include "support/value_of.hpp"

namespace gompeicv::lens {
namespace {

constexpr ImageSize kSize{.width = 1280, .height = 800};

// A camera whose distortion needs every coefficient its model has.
struct Camera {
  std::string name;
  LensModel model;
  Intrinsics intrinsics;
};

std::vector<Camera> cameras() {
  const auto openCv = [](const OpenCVDistortion& distortion) {
    return Intrinsics{.fx = 800.0, .fy = 820.0, .cx = 650.0, .cy = 390.0, .distortion = distortion};
  };
  OpenCVDistortion d{.k1 = -0.1, .k2 = 0.03};
  std::vector<Camera> all;
  all.push_back({"Radial2", LensModel::Radial2, openCv(d)});
  d.p1 = 0.002;
  d.p2 = -0.003;
  all.push_back({"Radial2Tangential", LensModel::Radial2Tangential, openCv(d)});
  d.k3 = -0.01;
  all.push_back({"Radial3Tangential", LensModel::Radial3Tangential, openCv(d)});
  d.k4 = -0.05;
  d.k5 = 0.02;
  d.k6 = -0.005;
  all.push_back({"Rational", LensModel::Rational, openCv(d)});
  d.s1 = 0.004;
  d.s2 = -0.002;
  d.s3 = -0.003;
  d.s4 = 0.001;
  all.push_back({"RationalThinPrism", LensModel::RationalThinPrism, openCv(d)});
  d.tauX = 0.02;
  d.tauY = -0.03;
  all.push_back({"Full", LensModel::Full, openCv(d)});
  all.push_back({"Fisheye", LensModel::Fisheye,
                 Intrinsics{.fx = 600.0,
                            .fy = 610.0,
                            .cx = 650.0,
                            .cy = 390.0,
                            .distortion = FisheyeDistortion{
                                .k1 = 0.03, .k2 = -0.01, .k3 = 0.004, .k4 = -0.001}}});
  return all;
}

Camera cameraNamed(const std::string& name) {
  for (const Camera& camera : cameras()) {
    if (camera.name == name) {
      return camera;
    }
  }
  ADD_FAILURE() << "no camera " << name;
  return {};
}

SolverInput inputFor(const Camera& camera) {
  SolverInput input;
  input.views = viewsOf(camera.intrinsics, tiltedPoses(camera.intrinsics, kSize), kSize);
  input.width = kSize.width;
  input.height = kSize.height;
  input.lensModel = camera.model;
  return input;
}

// How far the solution's corners are from the pixels: squared, and added up.
double squaredError(const SolverSolution& solution, const std::vector<BoardView>& views) {
  if (solution.poses.size() != views.size()) {
    ADD_FAILURE() << solution.poses.size() << " poses for " << views.size() << " views";
    return std::numeric_limits<double>::quiet_NaN();
  }
  double sum = 0.0;
  for (std::size_t i = 0; i < views.size(); ++i) {
    const auto pixels = project(solution.intrinsics, solution.poses[i], views[i].points);
    for (std::size_t corner = 0; corner < pixels.size(); ++corner) {
      sum += (valueOf(pixels[corner]) - views[i].pixels[corner]).squaredNorm();
    }
  }
  return sum;
}

void expectError(const std::variant<SolverSolution, SolverError>& result, const SolverError want) {
  const auto* error = std::get_if<SolverError>(&result);
  ASSERT_NE(error, nullptr) << "it gave a solution";
  EXPECT_EQ(*error, want);
}

// For pictures that no camera can be fitted to. Solvers can differ on which of the two it is.
void expectNoFit(const std::variant<SolverSolution, SolverError>& result) {
  const auto* error = std::get_if<SolverError>(&result);
  ASSERT_NE(error, nullptr) << "it gave a solution";
  EXPECT_TRUE(*error == SolverError::DidNotConverge || *error == SolverError::DegenerateViews);
}

// Every solver has to pass the same tests (docs/decisions/D6-solver-interface.md).
template <typename SolverType>
class SolverTest : public testing::Test {
 protected:
  SolverType solver;
};
using Solvers = testing::Types<OpenCVSolver>;
TYPED_TEST_SUITE(SolverTest, Solvers);

TYPED_TEST(SolverTest, RecoversTheCameraAndPosesWithoutNoise) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    const auto poses = tiltedPoses(camera.intrinsics, kSize);

    const auto result = this->solver.solve(inputFor(camera));

    const auto* solution = std::get_if<SolverSolution>(&result);
    if (solution == nullptr) {
      ADD_FAILURE() << "no solution";
      continue;
    }
    // Not the coefficients: the bigger models have different ones that bend light the same.
    EXPECT_LT(mappingError(camera.intrinsics, solution->intrinsics, kSize), 0.01);
    if (solution->poses.size() != poses.size()) {
      ADD_FAILURE() << solution->poses.size() << " poses for " << poses.size() << " views";
      continue;
    }
    for (std::size_t i = 0; i < poses.size(); ++i) {
      SCOPED_TRACE(i);
      EXPECT_LT((solution->poses[i].rotation - poses[i].rotation).norm(), 1e-3);
      EXPECT_LT((solution->poses[i].translation - poses[i].translation).norm(), 1e-3);
    }
  }
}

// The best fit follows some of the noise, so it's closer to the noisy corners than the true
// camera is. A solver that stops early, or in the wrong place, isn't.
TYPED_TEST(SolverTest, FitsNoisyCornersBetterThanTheTrueCamera) {
  for (const Camera& camera : cameras()) {
    SCOPED_TRACE(camera.name);
    SolverInput input = inputFor(camera);
    addNoise(input.views, 0.1, 1);

    const auto result = this->solver.solve(input);

    const auto* solution = std::get_if<SolverSolution>(&result);
    if (solution == nullptr) {
      ADD_FAILURE() << "no solution";
      continue;
    }
    const SolverSolution truth{.intrinsics = camera.intrinsics,
                               .poses = tiltedPoses(camera.intrinsics, kSize)};
    EXPECT_LT(squaredError(*solution, input.views), squaredError(truth, input.views));
  }
}

// The target in docs/CALIBRATION.md, as the RMS over several sets of noise because one set
// varies a lot. Models bigger than these need more than 20 pictures to reach it.
TYPED_TEST(SolverTest, MeetsTheAccuracyTargetWithNoise) {
  constexpr int kSeeds = 5;
  for (const std::string name : {"Radial2", "Radial2Tangential", "Radial3Tangential", "Fisheye"}) {
    SCOPED_TRACE(name);
    const Camera camera = cameraNamed(name);
    double squares = 0.0;
    for (std::uint32_t seed = 1; seed <= kSeeds; ++seed) {
      SolverInput input = inputFor(camera);
      addNoise(input.views, 0.1, seed);

      const auto result = this->solver.solve(input);

      const auto* solution = std::get_if<SolverSolution>(&result);
      if (solution == nullptr) {
        ADD_FAILURE() << "no solution with seed " << seed;
        continue;
      }
      squares += std::pow(mappingError(camera.intrinsics, solution->intrinsics, kSize), 2);
    }
    EXPECT_LT(std::sqrt(squares / kSeeds), 0.3);
  }
}

// Fits a camera that needs all 14 coefficients, so any the model leaves free will move.
TYPED_TEST(SolverTest, CoefficientsOutsideTheModelStayZero) {
  // How many of the 14 each model uses, in the order OpenCVDistortion declares them.
  struct Used {
    LensModel model;
    std::size_t count;
  };
  constexpr std::array<Used, 6> kUsed{{{LensModel::Radial2, 2},
                                       {LensModel::Radial2Tangential, 4},
                                       {LensModel::Radial3Tangential, 5},
                                       {LensModel::Rational, 8},
                                       {LensModel::RationalThinPrism, 12},
                                       {LensModel::Full, 14}}};
  SolverInput input = inputFor(cameraNamed("Full"));
  for (const auto& [model, count] : kUsed) {
    SCOPED_TRACE(count);
    input.lensModel = model;

    const auto result = this->solver.solve(input);

    const auto* solution = std::get_if<SolverSolution>(&result);
    if (solution == nullptr) {
      ADD_FAILURE() << "no solution";
      continue;
    }
    const auto* distortion = std::get_if<OpenCVDistortion>(&solution->intrinsics.distortion);
    if (distortion == nullptr) {
      ADD_FAILURE() << "not OpenCVDistortion";
      continue;
    }
    const std::vector<double> coefficients = distortion->distortionCoefficients();
    for (std::size_t i = 0; i < coefficients.size(); ++i) {
      SCOPED_TRACE(i);
      if (i < count) {
        EXPECT_NE(coefficients[i], 0.0);
      } else {
        EXPECT_EQ(coefficients[i], 0.0);
      }
    }
  }
}

TYPED_TEST(SolverTest, AGuessLeadsToTheSameCamera) {
  for (const std::string name : {"Radial3Tangential", "Fisheye"}) {
    SCOPED_TRACE(name);
    const Camera camera = cameraNamed(name);
    SolverInput input = inputFor(camera);
    Intrinsics guess = camera.intrinsics;
    guess.fx *= 1.05;
    guess.fy *= 0.97;
    guess.cx += 12.0;
    guess.cy -= 8.0;
    input.initialGuess = guess;

    const auto result = this->solver.solve(input);

    const auto* solution = std::get_if<SolverSolution>(&result);
    if (solution == nullptr) {
      ADD_FAILURE() << "no solution";
      continue;
    }
    EXPECT_LT(mappingError(camera.intrinsics, solution->intrinsics, kSize), 0.01);
  }
}

// OpenCV can't find its own starting point unless the corners are all in one plane, so this
// fails if the guess isn't used.
TYPED_TEST(SolverTest, AGuessIsWhereTheFitStarts) {
  const Camera camera = cameraNamed("Radial2");
  SolverInput input = inputFor(camera);
  input.views.clear();
  std::vector<Eigen::Vector3d> corners = boardCorners();
  for (std::size_t i = 0; i < corners.size(); i += 2) {
    corners[i].z() = 0.05;
  }
  for (const BoardPose& pose : tiltedPoses(camera.intrinsics, kSize)) {
    BoardView view{.points = corners, .pixels = {}};
    for (const auto& pixel : project(camera.intrinsics, pose, corners)) {
      view.pixels.push_back(valueOf(pixel));
    }
    input.views.push_back(view);
  }
  input.initialGuess = Intrinsics{
      .fx = 840.0, .fy = 800.0, .cx = 640.0, .cy = 400.0, .distortion = OpenCVDistortion{}};

  const auto result = this->solver.solve(input);

  const auto* solution = std::get_if<SolverSolution>(&result);
  ASSERT_NE(solution, nullptr);
  EXPECT_LT(mappingError(camera.intrinsics, solution->intrinsics, kSize), 0.01);
}

// A guess can come from a bigger model. Its extra coefficients aren't in this one.
TYPED_TEST(SolverTest, AGuessDoesNotAddCoefficientsToTheModel) {
  for (const auto& [name, count] : {std::pair{"Radial2", 2U}, std::pair{"Radial2Tangential", 4U},
                                    std::pair{"Radial3Tangential", 5U}, std::pair{"Rational", 8U},
                                    std::pair{"RationalThinPrism", 12U}}) {
    SCOPED_TRACE(name);
    SolverInput input = inputFor(cameraNamed(name));
    input.initialGuess = cameraNamed("Full").intrinsics;

    const auto result = this->solver.solve(input);

    const auto* solution = std::get_if<SolverSolution>(&result);
    if (solution == nullptr) {
      ADD_FAILURE() << "no solution";
      continue;
    }
    const std::vector<double> coefficients =
        std::get<OpenCVDistortion>(solution->intrinsics.distortion).distortionCoefficients();
    for (std::size_t i = count; i < coefficients.size(); ++i) {
      EXPECT_EQ(coefficients[i], 0.0) << i;
    }
  }
}

TYPED_TEST(SolverTest, AGuessOfTheOtherTypeIsInvalid) {
  const Camera openCv = cameraNamed("Radial2");
  const Camera fisheye = cameraNamed("Fisheye");

  SolverInput input = inputFor(openCv);
  input.initialGuess = fisheye.intrinsics;
  expectError(this->solver.solve(input), SolverError::InvalidInput);

  input = inputFor(fisheye);
  input.initialGuess = openCv.intrinsics;
  expectError(this->solver.solve(input), SolverError::InvalidInput);
}

TYPED_TEST(SolverTest, MismatchedPointsAndPixelsAreInvalid) {
  SolverInput input = inputFor(cameraNamed("Radial2"));
  input.views[3].pixels.pop_back();

  expectError(this->solver.solve(input), SolverError::InvalidInput);
}

// Four corners are the fewest that give a flat board's pose.
TYPED_TEST(SolverTest, AViewWithFewerThanFourCornersIsInvalid) {
  SolverInput input = inputFor(cameraNamed("Radial2"));
  input.views[3].points.resize(3);
  input.views[3].pixels.resize(3);

  expectError(this->solver.solve(input), SolverError::InvalidInput);
}

TYPED_TEST(SolverTest, AnEmptyPictureSizeIsInvalid) {
  SolverInput input = inputFor(cameraNamed("Radial2"));
  input.width = 0;
  expectError(this->solver.solve(input), SolverError::InvalidInput);

  input = inputFor(cameraNamed("Radial2"));
  input.height = 0;
  expectError(this->solver.solve(input), SolverError::InvalidInput);
}

// A view of a flat board gives two facts about fx, fy, cx and cy, so one isn't enough.
TYPED_TEST(SolverTest, FewerThanTwoViewsAreTooFew) {
  for (const std::string name : {"Radial2", "Fisheye"}) {
    SCOPED_TRACE(name);
    SolverInput input = inputFor(cameraNamed(name));
    input.views.resize(1);
    expectError(this->solver.solve(input), SolverError::TooFewViews);

    input.views.clear();
    expectError(this->solver.solve(input), SolverError::TooFewViews);
  }
}

TYPED_TEST(SolverTest, TwoViewsAreEnough) {
  const Camera camera = cameraNamed("Radial2");
  SolverInput input = inputFor(camera);
  input.views.resize(2);

  const auto result = this->solver.solve(input);

  const auto* solution = std::get_if<SolverSolution>(&result);
  ASSERT_NE(solution, nullptr);
  EXPECT_LT(mappingError(camera.intrinsics, solution->intrinsics, kSize), 0.01);
}

TYPED_TEST(SolverTest, CornersInALineGiveAnError) {
  for (const std::string name : {"Radial2", "Fisheye"}) {
    SCOPED_TRACE(name);
    SolverInput input = inputFor(cameraNamed(name));
    BoardView line;
    for (int i = 0; i < 8; ++i) {
      line.points.emplace_back(0.03 * i, 0.0, 0.0);
      line.pixels.emplace_back(100.0 + 90.0 * i, 300.0 + 5.0 * i);
    }
    input.views = {line, line};
    expectNoFit(this->solver.solve(input));
  }
}

// With two pictures, OpenCV's fisheye fit gives back its starting values instead of failing.
TYPED_TEST(SolverTest, CornersOnOnePixelGiveAnError) {
  for (const std::string name : {"Radial2", "Fisheye"}) {
    for (const std::size_t count : {2U, 3U}) {
      SCOPED_TRACE(name + " with " + std::to_string(count) + " pictures");
      SolverInput input = inputFor(cameraNamed(name));
      input.views.resize(count);
      for (BoardView& view : input.views) {
        for (Eigen::Vector2d& pixel : view.pixels) {
          pixel = {500.0, 400.0};
        }
      }
      expectNoFit(this->solver.solve(input));
    }
  }
}

// Not for fisheye: its angles don't scale with distance, so face-on views do say a little
// about its focal length.
TYPED_TEST(SolverTest, FaceOnViewsAreDegenerate) {
  for (const std::string name : {"Radial2", "Radial3Tangential", "Rational", "Full"}) {
    const Camera camera = cameraNamed(name);
    SolverInput input = inputFor(camera);
    const std::vector<BoardView> views = viewsOf(camera.intrinsics, faceOnPoses(), kSize);
    for (const double noise : {0.0, 0.1, 0.5}) {
      SCOPED_TRACE(name + " with noise " + std::to_string(noise));
      input.views = views;
      addNoise(input.views, noise, 1);
      expectError(this->solver.solve(input), SolverError::DegenerateViews);
    }
  }
}

// The other side of the test above: a few tilted pictures are enough for every model.
TYPED_TEST(SolverTest, ThreeTiltedViewsAreNotDegenerate) {
  for (const Camera& camera : cameras()) {
    for (const double noise : {0.0, 0.5}) {
      SCOPED_TRACE(camera.name + " with noise " + std::to_string(noise));
      SolverInput input = inputFor(camera);
      input.views.resize(3);
      addNoise(input.views, noise, 1);
      EXPECT_TRUE(std::holds_alternative<SolverSolution>(this->solver.solve(input)));
    }
  }
}

}  // namespace
}  // namespace gompeicv::lens
