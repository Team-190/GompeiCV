#include "degenerate.hpp"

#include <Eigen/Dense>
#include <cstddef>

#include "gompeilens/lens.hpp"
#include "lens_model.hpp"

namespace gompeilens {
namespace {

// The most a focal length may be uncertain by, as a fraction of itself, if each corner is
// a pixel off. With noise up to half a pixel, the test cameras give 0.12 or less from 3 or
// more tilted pictures, and 0.5 or more from face-on ones.
constexpr double kMaxFocalLengthUncertainty = 0.3;

// What's left of the columns after taking away all that the other columns can make.
Eigen::MatrixXd remainder(const Eigen::MatrixXd& columns, const Eigen::MatrixXd& others) {
  // The columns' sizes are far apart, so without this some would be taken for zero.
  const Eigen::MatrixXd scaled = others.colwise().normalized();
  return columns - scaled * scaled.colPivHouseholderQr().solve(columns);
}

}  // namespace

bool isDegenerate(const SolverInput& input, const SolverSolution& solution) {
  // The parameters the fit can change are the Jacobian's first columns: fx, fy, cx, cy,
  // then the lens model's coefficients.
  const Eigen::Index freeColumns = 4 + coefficientCount(input.lensModel);

  // How the corners move with each free parameter, less what moving the boards could undo.
  Eigen::MatrixXd jacobian(0, freeColumns);
  for (std::size_t i = 0; i < input.views.size(); ++i) {
    const Eigen::MatrixXd view =
        projectWithJacobian(solution.intrinsics, solution.poses[i], input.views[i].points).jacobian;
    const Eigen::Index poseColumns = view.cols() - intrinsicCount(solution.intrinsics);
    jacobian.conservativeResize(jacobian.rows() + view.rows(), Eigen::NoChange);
    jacobian.bottomRows(view.rows()) =
        remainder(view.leftCols(freeColumns), view.rightCols(poseColumns));
  }

  // Then less what the other free parameters could undo. A focal length's standard
  // deviation is one over the length of what's left of its column.
  const Eigen::Vector2d focalLengths(solution.intrinsics.fx, solution.intrinsics.fy);
  for (Eigen::Index i = 0; i < 2; ++i) {
    Eigen::MatrixXd others(jacobian.rows(), freeColumns - 1);
    others << jacobian.leftCols(i), jacobian.rightCols(freeColumns - 1 - i);
    const double length = remainder(jacobian.col(i), others).norm();
    // Written so that a NaN, or a negative focal length, counts as degenerate.
    if (!(length * focalLengths[i] * kMaxFocalLengthUncertainty >= 1.0)) {
      return true;
    }
  }
  return false;
}

}  // namespace gompeilens
