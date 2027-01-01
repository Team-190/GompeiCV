#include "solver/cost.hpp"

#include <cstddef>
#include <limits>
#include <variant>
#include <vector>

#include "gompeicv/lens/lens.hpp"

namespace gompeicv::lens {

std::optional<Eigen::VectorXd> cornerErrors(
    const std::span<const std::optional<Eigen::Vector2d>> projected,
    const std::span<const Eigen::Vector2d> seen) {
  Eigen::VectorXd errors(2 * static_cast<Eigen::Index>(seen.size()));
  for (std::size_t i = 0; i < seen.size(); ++i) {
    const auto& pixel = projected[i];
    if (!pixel.has_value()) {
      return std::nullopt;
    }
    errors.segment<2>(2 * static_cast<Eigen::Index>(i)) = *pixel - seen[i];
  }
  if (!errors.allFinite()) {
    return std::nullopt;
  }
  return errors;
}

double cost(const SolverInput& input, const SolverSolution& solution, const double priorWeight) {
  double sum = 0.0;
  for (std::size_t i = 0; i < input.views.size(); ++i) {
    const BoardView& view = input.views[i];
    const auto errors =
        cornerErrors(project(solution.intrinsics, solution.poses[i], view.points), view.pixels);
    if (!errors.has_value()) {
      return std::numeric_limits<double>::infinity();
    }
    sum += errors->squaredNorm();
  }

  const std::vector<double> coefficients =
      std::visit([](const auto& distortion) { return distortion.distortionCoefficients(); },
                 solution.intrinsics.distortion);
  for (const double coefficient : coefficients) {
    sum += priorWeight * coefficient * coefficient;
  }
  return sum;
}

}  // namespace gompeicv::lens
