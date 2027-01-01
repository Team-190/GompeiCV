#include "solver/check_input.hpp"

#include <optional>
#include <variant>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens_model.hpp"

namespace gompeicv::lens {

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

}  // namespace gompeicv::lens
