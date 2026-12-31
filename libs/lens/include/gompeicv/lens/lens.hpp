#pragma once
#include <Eigen/Core>
#include <optional>
#include <span>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"

namespace gompeicv::lens {

// Where the board is: board -> camera. rotation is a rotation vector (its direction
// is the axis, its length the angle in radians), and translation is in metres.
//
// Not an Eigen::Isometry3d, because the Jacobian's columns are for exactly these six
// numbers, and turning a matrix back into a rotation vector isn't one-to-one.
struct BoardPose {
  Eigen::Vector3d rotation = Eigen::Vector3d::Zero();
  Eigen::Vector3d translation = Eigen::Vector3d::Zero();
};

// How many numbers the intrinsics have: fx, fy, cx, cy and the model's distortion
// coefficients. It's also the Jacobian column where the board pose starts.
int intrinsicCount(const Intrinsics& intrinsics);

// The pixel for each point, in the same order, or nothing for a point that isn't in
// front of the camera. Points are in the board's frame, in metres. A pixel can be
// outside the image, because the intrinsics don't know the image's size.
std::vector<std::optional<Eigen::Vector2d>> project(const Intrinsics& intrinsics,
                                                    const BoardPose& pose,
                                                    std::span<const Eigen::Vector3d> points);

// The pixels, and how they change with each parameter.
//
// The Jacobian has two rows per point, x then y, so point i has rows 2i and 2i + 1.
// They're zero if the point has no pixel. The columns, for both models:
//   fx, fy
//   cx, cy
//   distortion, in the order its struct declares it
//   rotation, 3
//   translation, 3
struct ProjectionWithJacobian {
  std::vector<std::optional<Eigen::Vector2d>> pixels;
  Eigen::MatrixXd jacobian;
};

// The same pixels as project, with their Jacobian.
ProjectionWithJacobian projectWithJacobian(const Intrinsics& intrinsics, const BoardPose& pose,
                                           std::span<const Eigen::Vector3d> points);

// The direction each pixel's light came from, in the same order: (x/z, y/z, 1) in the
// camera's frame. It's a direction and not a point, because every point along it lands
// on the same pixel. Nothing for a pixel whose direction can't be found, such as one
// further out than the lens model reaches.
std::vector<std::optional<Eigen::Vector3d>> unproject(const Intrinsics& intrinsics,
                                                      std::span<const Eigen::Vector2d> pixels);

}  // namespace gompeicv::lens
