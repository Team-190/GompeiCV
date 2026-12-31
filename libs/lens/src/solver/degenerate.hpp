#pragma once

#include "gompeicv/lens/solver/solver.hpp"

namespace gompeicv::lens {

// Whether the pictures are too alike to give the focal length, such as when the board
// faces the camera in all of them. A longer lens further away then gives the same
// pictures, so the solution's focal length is arbitrary, however well it fits.
bool isDegenerate(const SolverInput& input, const SolverSolution& solution);

}  // namespace gompeicv::lens
