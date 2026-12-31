#pragma once

#include <Eigen/Core>
#include <span>

#include "gompeilens/lens/lens.hpp"
#include "gompeilens/solver/solver.hpp"

namespace gompeilens {

// What one picture says about the parameters the fit can change, once its unknown board pose
// is accounted for: A in docs/CALIBRATION.md. Pictures' information adds up. variance is the
// corner noise's, in squared pixels.
Eigen::MatrixXd viewInformation(const Intrinsics& intrinsics, const BoardPose& pose,
                                std::span<const Eigen::Vector3d> points, LensModel lensModel,
                                double variance);

}  // namespace gompeilens
