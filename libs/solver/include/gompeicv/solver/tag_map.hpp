#pragma once

#include <Eigen/Geometry>
#include <map>
#include <optional>

namespace gompeicv::solver {

// Where a tag is, and how big it is.
struct MappedTag {
  Eigen::Isometry3d fieldFromTag = Eigen::Isometry3d::Identity();
  // The width of the black square, in metres.
  double size = 0.0;
  // How well the tag is placed, if that's known. The order is x, y, z, roll, pitch, yaw, in
  // metres and radians: position along the field's axes, then a small rotation about them.
  // GTSAM's order and axes are different (docs/RESULTS.md, covariance).
  std::optional<Eigen::Matrix<double, 6, 6>> covariance;
};

// The known tags, by id.
using TagMap = std::map<int, MappedTag>;

}  // namespace gompeicv::solver
