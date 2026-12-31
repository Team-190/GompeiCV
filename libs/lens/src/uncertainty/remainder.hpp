#pragma once

#include <Eigen/Core>

namespace gompeicv::lens {

// What's left of the columns after taking away all that the other columns can make.
Eigen::MatrixXd remainder(const Eigen::MatrixXd& columns, const Eigen::MatrixXd& others);

}  // namespace gompeicv::lens
