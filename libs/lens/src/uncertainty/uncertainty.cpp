#include "gompeicv/lens/uncertainty/uncertainty.hpp"

#include <Eigen/Cholesky>
#include <Eigen/Core>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/lens_model.hpp"
#include "lens_reach.hpp"
#include "uncertainty/remainder.hpp"
#include "uncertainty/view_information.hpp"

namespace gompeicv::lens {
namespace {

constexpr Eigen::Index kCameraMatrixParameterCount = 4;  // fx, fy, cx, cy
constexpr Eigen::Index kPoseParameterCount = 6;
constexpr Eigen::Index kRotationParameterCount = 3;

// The prior's standard deviation for a distortion coefficient. In simulation, larger ones made
// the rational models' expected error too high (docs/CALIBRATION.md).
constexpr double kCoefficientDeviation = 1.0;

// The pixels the expected mapping error is averaged over.
constexpr int kGridColumns = 17;
constexpr int kGridRows = 11;

// The variance of the corners' noise, in x and in y. Nothing if the corners don't give more
// numbers than the fit has unknowns.
std::optional<double> noiseVariance(const SolverInput& input, const SolverSolution& solution,
                                    const Eigen::Index freeParameters) {
  double squaredError = 0.0;
  Eigen::Index numbers = 0;
  for (std::size_t i = 0; i < input.views.size(); ++i) {
    const BoardView& view = input.views[i];
    const auto pixels = project(solution.intrinsics, solution.poses[i], view.points);
    for (std::size_t corner = 0; corner < pixels.size(); ++corner) {
      if (const auto& pixel = pixels[corner]; pixel.has_value()) {
        squaredError += (*pixel - view.pixels[corner]).squaredNorm();
        numbers += 2;
      }
    }
  }

  const Eigen::Index unknowns =
      freeParameters + kPoseParameterCount * static_cast<Eigen::Index>(input.views.size());
  if (numbers <= unknowns) {
    return std::nullopt;
  }
  return squaredError / static_cast<double>(numbers - unknowns);
}

// What's assumed before any pictures. It's weak, and is there so that parameters the pictures
// can't tell apart don't get a huge uncertainty.
Eigen::MatrixXd priorInformation(const Eigen::Index freeParameters, const int width) {
  Eigen::VectorXd deviations = Eigen::VectorXd::Constant(freeParameters, kCoefficientDeviation);
  deviations.head(kCameraMatrixParameterCount).setConstant(width);
  return deviations.array().square().inverse().matrix().asDiagonal();
}

// How much an error in each free parameter moves the picture's pixels, less what turning the
// camera could undo: H in docs/CALIBRATION.md. Nothing if
// the lens model breaks down inside the picture.
std::optional<Eigen::MatrixXd> pixelSensitivity(const Intrinsics& intrinsics,
                                                const Eigen::Index freeParameters, const int width,
                                                const int height) {
  std::vector<Eigen::Vector2d> pixels;
  for (int row = 0; row < kGridRows; ++row) {
    for (int column = 0; column < kGridColumns; ++column) {
      pixels.emplace_back(static_cast<double>(column) / (kGridColumns - 1) * (width - 1),
                          static_cast<double>(row) / (kGridRows - 1) * (height - 1));
    }
  }
  std::vector<Eigen::Vector3d> directions;
  const auto unprojected = unproject(intrinsics, pixels);
  if (!reachesWholePicture(intrinsics, unprojected)) {
    return std::nullopt;
  }
  for (const auto& direction : unprojected) {
    if (direction.has_value()) {
      directions.push_back(*direction);
    }
  }
  if (directions.empty()) {
    return std::nullopt;
  }

  const Eigen::MatrixXd jacobian =
      projectWithJacobian(intrinsics, BoardPose{}, directions).jacobian;
  const Eigen::MatrixXd left =
      remainder(jacobian.leftCols(freeParameters),
                jacobian.middleCols(intrinsicCount(intrinsics), kRotationParameterCount));
  return left.transpose() * left / static_cast<double>(directions.size());
}

}  // namespace

std::optional<Uncertainty> uncertainty(const SolverInput& input, const SolverSolution& solution) {
  const Eigen::Index freeParameters =
      kCameraMatrixParameterCount + coefficientCount(input.lensModel);
  const auto variance = noiseVariance(input, solution, freeParameters);
  if (!variance.has_value()) {
    return std::nullopt;
  }

  Eigen::MatrixXd information = priorInformation(freeParameters, input.width);
  for (std::size_t i = 0; i < input.views.size(); ++i) {
    information += viewInformation(solution.intrinsics, solution.poses[i], input.views[i].points,
                                   input.lensModel, *variance);
  }

  const Eigen::LDLT<Eigen::MatrixXd> factored(information);
  const auto sensitivity =
      pixelSensitivity(solution.intrinsics, freeParameters, input.width, input.height);
  if (!sensitivity.has_value()) {
    return std::nullopt;
  }
  return Uncertainty{
      .cornerNoise = std::sqrt(*variance),
      .covariance = factored.solve(Eigen::MatrixXd::Identity(freeParameters, freeParameters)),
      .expectedMappingError = factored.solve(*sensitivity).trace()};
}

}  // namespace gompeicv::lens
