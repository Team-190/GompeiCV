#include "gompeicv/lens/solver/opencv_solver.hpp"

#include <algorithm>
#include <cstddef>
#include <opencv2/calib3d.hpp>
#include <optional>
#include <variant>
#include <vector>

#include "gompeicv/lens/lens_model.hpp"
#include "opencv/opencv.hpp"
#include "solver/degenerate.hpp"

namespace gompeicv::lens {
namespace {

// The flags that let the fit change only the lens model's coefficients. They're for
// cv::fisheye::calibrate with Fisheye, and for cv::calibrateCamera with the rest.
int calibrationFlags(LensModel lensModel) {
  switch (lensModel) {
    case LensModel::Radial2:
      return cv::CALIB_ZERO_TANGENT_DIST | cv::CALIB_FIX_K3;
    case LensModel::Radial2Tangential:
      return cv::CALIB_FIX_K3;
    case LensModel::Radial3Tangential:
      return 0;
    case LensModel::Rational:
      return cv::CALIB_RATIONAL_MODEL;
    case LensModel::RationalThinPrism:
      return cv::CALIB_RATIONAL_MODEL | cv::CALIB_THIN_PRISM_MODEL;
    case LensModel::Full:
      return cv::CALIB_RATIONAL_MODEL | cv::CALIB_THIN_PRISM_MODEL | cv::CALIB_TILTED_MODEL;
    case LensModel::Fisheye:
      // Intrinsics has no skew, so the fit can't use any.
      return cv::fisheye::CALIB_RECOMPUTE_EXTRINSIC | cv::fisheye::CALIB_FIX_SKEW;
  }
  return 0;  // LCOV_EXCL_LINE: the switch has every lens model
}

std::optional<SolverError> checkInput(const SolverInput& input) {
  if (input.width <= 0 || input.height <= 0) {
    return SolverError::InvalidInput;
  }
  for (const auto& [points, pixels] : input.views) {
    if (pixels.size() != points.size() || pixels.size() < 4) {
      return SolverError::InvalidInput;
    }
  }
  if (input.initialGuess.has_value()) {
    const bool guessIsFisheye =
        std::holds_alternative<FisheyeDistortion>(input.initialGuess->distortion);
    if (const bool modelIsFisheye = input.lensModel == LensModel::Fisheye;
        guessIsFisheye != modelIsFisheye) {
      return SolverError::InvalidInput;
    }
  }

  if (input.views.size() < 2) {
    return SolverError::TooFewViews;
  }

  return std::nullopt;
}

// The guess's coefficients, without the ones the lens model doesn't have: the fit would
// keep those as they are.
cv::Mat startingCoefficients(const Intrinsics& guess, LensModel lensModel) {
  std::vector<double> coefficients = std::visit(
      [](const auto& distortion) { return distortion.distortionCoefficients(); }, guess.distortion);
  const auto count = static_cast<std::size_t>(coefficientCount(lensModel));
  coefficients.resize(count);
  if (lensModel != LensModel::Fisheye) {
    // cv::calibrateCamera wants at least k1, k2, p1, p2 and k3. The new ones are zero.
    coefficients.resize(std::max(count, std::size_t{5}));
  }
  return cv::Mat(coefficients, true);
}

}  // namespace

std::variant<SolverSolution, SolverError> OpenCVSolver::solve(const SolverInput& input) const {
  if (const auto inputError = checkInput(input); inputError.has_value()) {
    return inputError.value();
  }

  std::vector<std::vector<cv::Point3f>> points;
  std::vector<std::vector<cv::Point2f>> pixels;
  points.reserve(input.views.size());
  pixels.reserve(input.views.size());
  for (const auto& view : input.views) {
    points.push_back(toPoints3f(view.points));
    pixels.push_back(toPoints2f(view.pixels));
  }

  const cv::Size imageSize(input.width, input.height);
  const bool isFisheye = input.lensModel == LensModel::Fisheye;

  cv::Mat fittedMatrix;
  cv::Mat fittedCoefficients;
  std::vector<cv::Vec3d> rotations;
  std::vector<cv::Vec3d> translations;
  if (input.initialGuess.has_value()) {
    fittedMatrix = cv::Mat(cameraMatrix(*input.initialGuess));
    fittedCoefficients = startingCoefficients(*input.initialGuess, input.lensModel);
  }

  int flags = calibrationFlags(input.lensModel);
  try {
    if (isFisheye) {
      if (input.initialGuess.has_value()) {
        flags |= cv::fisheye::CALIB_USE_INTRINSIC_GUESS;
      }
      cv::fisheye::calibrate(points, pixels, imageSize, fittedMatrix, fittedCoefficients, rotations,
                             translations, flags, stoppingCriteria());
    } else {
      if (input.initialGuess.has_value()) {
        flags |= cv::CALIB_USE_INTRINSIC_GUESS;
      }
      cv::calibrateCamera(points, pixels, imageSize, fittedMatrix, fittedCoefficients, rotations,
                          translations, flags, stoppingCriteria());
    }
  } catch (const cv::Exception&) {
    // OpenCV throws when the corners don't allow a fit, such as when they're all in a line.
    return SolverError::DidNotConverge;
  }

  // Other corners it can't fit give NaNs instead.
  for (const cv::Mat& fitted :
       {fittedMatrix, fittedCoefficients, cv::Mat(rotations), cv::Mat(translations)}) {
    if (!cv::checkRange(fitted)) {
      return SolverError::DidNotConverge;
    }
  }

  const std::vector<double> coefficients(fittedCoefficients.begin<double>(),
                                         fittedCoefficients.end<double>());
  SolverSolution solution;
  if (isFisheye) {
    solution.intrinsics =
        toIntrinsics(fittedMatrix, FisheyeDistortion::fromCoefficients(coefficients));
  } else {
    solution.intrinsics =
        toIntrinsics(fittedMatrix, OpenCVDistortion::fromCoefficients(coefficients));
  }

  solution.poses.reserve(rotations.size());
  for (std::size_t i = 0; i < rotations.size(); ++i) {
    solution.poses.emplace_back(toVector3d(rotations[i]), toVector3d(translations[i]));
  }

  if (isDegenerate(input, solution)) {
    return SolverError::DegenerateViews;
  }
  return solution;
}

}  // namespace gompeicv::lens
