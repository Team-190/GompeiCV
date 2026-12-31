#pragma once
#include <Eigen/Core>
#include <optional>

#include "gompeicv/lens/solver/solver.hpp"

namespace gompeicv::lens {

// How far a solution can be trusted. It assumes the lens model is the right one, and only
// measures what the corners' noise does to it (docs/CALIBRATION.md, uncertainty).
struct Uncertainty {
  // The standard deviation of the corners' noise in x and in y, in pixels.
  double cornerNoise = 0.0;
  // Of the parameters the fit could change: fx, fy, cx, cy, then the lens model's
  // coefficients, in the order the distortion struct declares them.
  Eigen::MatrixXd covariance;
  // The mean squared distance a pixel is expected to be off by, over the whole picture, in
  // squared pixels. Show people its square root.
  double expectedMappingError = 0.0;
};

// The solution's uncertainty, whichever solver it came from. input is what the solver was
// given. Nothing if there are too few corners to tell the noise from the fit, or if the
// solution's lens model breaks down inside the picture. The rational models can do that and still
// match every corner.
std::optional<Uncertainty> uncertainty(const SolverInput& input, const SolverSolution& solution);

}  // namespace gompeicv::lens
