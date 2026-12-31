#include "uncertainty/remainder.hpp"

#include <Eigen/QR>

namespace gompeicv::lens {

Eigen::MatrixXd remainder(const Eigen::MatrixXd& columns, const Eigen::MatrixXd& others) {
  // The columns' sizes are far apart, so without this some would be taken for zero.
  const Eigen::MatrixXd scaled = others.colwise().normalized();
  return columns - scaled * scaled.colPivHouseholderQr().solve(columns);
}

}  // namespace gompeicv::lens
