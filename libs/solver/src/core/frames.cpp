#include "gompeicv/solver/frames.hpp"

namespace gompeicv::solver {

Eigen::Isometry3d wpilibCameraFromOpenCvCamera() {
  Eigen::Isometry3d wpilibFromOpenCv = Eigen::Isometry3d::Identity();
  // Each row is a WPILib axis: x is OpenCV's z, y is its -x and z is its -y.
  wpilibFromOpenCv.linear() << 0, 0, 1,  //
      -1, 0, 0,                          //
      0, -1, 0;
  return wpilibFromOpenCv;
}

std::array<Eigen::Vector3d, 4> tagCorners(const Eigen::Isometry3d& fieldFromTag,
                                          const double size) {
  const double half = size / 2;
  // Facing the tag, its y axis points to your right.
  return {
      fieldFromTag * Eigen::Vector3d(0, -half, half),
      fieldFromTag * Eigen::Vector3d(0, half, half),
      fieldFromTag * Eigen::Vector3d(0, half, -half),
      fieldFromTag * Eigen::Vector3d(0, -half, -half),
  };
}

}  // namespace gompeicv::solver
