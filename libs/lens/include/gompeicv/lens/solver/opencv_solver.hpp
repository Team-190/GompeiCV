#pragma once
#include <variant>

#include "gompeicv/lens/solver/solver.hpp"

namespace gompeicv::lens {

// Fits with cv::calibrateCamera, or cv::fisheye::calibrate for LensModel::Fisheye.
class OpenCVSolver final : public Solver {
 public:
  [[nodiscard]] std::variant<SolverSolution, SolverError> solve(
      const SolverInput& input) const override;
};

}  // namespace gompeicv::lens
