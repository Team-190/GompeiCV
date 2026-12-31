#include "uncertainty/view_information.hpp"

#include "gompeicv/lens/lens_model.hpp"
#include "uncertainty/remainder.hpp"

namespace gompeicv::lens {

Eigen::MatrixXd viewInformation(const Intrinsics& intrinsics, const BoardPose& pose,
                                const std::span<const Eigen::Vector3d> points,
                                const LensModel lensModel, const double variance) {
  const Eigen::MatrixXd jacobian = projectWithJacobian(intrinsics, pose, points).jacobian;
  const Eigen::Index freeColumns = 4 + coefficientCount(lensModel);
  const Eigen::Index poseColumns = jacobian.cols() - intrinsicCount(intrinsics);

  // How the corners move with each free parameter, less what moving the board could undo.
  const Eigen::MatrixXd left =
      remainder(jacobian.leftCols(freeColumns), jacobian.rightCols(poseColumns));
  return left.transpose() * left / variance;
}

}  // namespace gompeicv::lens
