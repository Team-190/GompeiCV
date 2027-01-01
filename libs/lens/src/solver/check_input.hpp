#pragma once

#include <optional>

#include "gompeicv/lens/solver/solver.hpp"

namespace gompeicv::lens {

// What's wrong with the input, or nothing if a solver can try it. Every solver starts with
// this, so that they all refuse the same input for the same reason.
std::optional<SolverError> checkInput(const SolverInput& input);

}  // namespace gompeicv::lens
