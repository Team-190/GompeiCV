#pragma once

#include <Eigen/Geometry>
#include <span>

namespace gompeicv::solver {

// The frame that fits a set of points best: its origin is in their middle, x is along their
// widest spread, and z along their narrowest. Which way each axis points means nothing.
struct PointsFrame {
  Eigen::Isometry3d fieldFromPoints = Eigen::Isometry3d::Identity();
  // Whether they're all on the frame's xy plane, so that a pose found from them can flip. A
  // centimetre of slack is allowed, because tags on one wall are never placed perfectly and
  // can still flip.
  bool coplanar = false;
};

PointsFrame frameOf(std::span<const Eigen::Vector3d> points);

// Turns a plane's frame so that OpenCV's IPPE can use it. IPPE has two faults on perfect
// corners, which a simulator can give it:
//  - It loses the pose if the camera is turned 180 degrees from the frame, as it is for an
//    upright tag in the frame IPPE_SQUARE needs. So z has to point away from the camera, and
//    x roughly to the image's right.
//  - It returns NaN if x is exactly level with the image. So x is then turned a bit further,
//    by an angle nothing real is likely to have.
//
// The directions are where the camera saw each point, as (x/z, y/z).
Eigen::Isometry3d turnedForIppe(Eigen::Isometry3d fieldFromPlane,
                                std::span<const Eigen::Vector3d> points,
                                std::span<const Eigen::Vector2d> directions);

}  // namespace gompeicv::solver
