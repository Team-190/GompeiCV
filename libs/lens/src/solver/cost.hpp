#pragma once

#include <Eigen/Core>
#include <optional>
#include <span>

#include "gompeicv/lens/solver/solver.hpp"

namespace gompeicv::lens {

// How far each corner landed from where it was seen, in pixels: projected less seen. Corner i
// has rows 2i and 2i + 1, x then y, like the Jacobian. projected is what project gives.
//
// Nothing if a corner has no pixel, or one that isn't finite. Leaving that corner out instead
// would make a step that puts it behind the camera look like a good one.
std::optional<Eigen::VectorXd> cornerErrors(
    std::span<const std::optional<Eigen::Vector2d>> projected,
    std::span<const Eigen::Vector2d> seen);

// What our own solver makes as small as it can: every corner's squared error, in squared
// pixels, and the prior that pulls the distortion coefficients towards zero. Infinite if
// cornerErrors has nothing for one of the pictures. The solution needs a pose for each.
//
// priorWeight is what a coefficient of 1 costs: the corner noise's variance over the prior's
// (docs/stages/STAGE-1-calibration.md, the maths). Zero turns the prior off.
double cost(const SolverInput& input, const SolverSolution& solution, double priorWeight);

}  // namespace gompeicv::lens
