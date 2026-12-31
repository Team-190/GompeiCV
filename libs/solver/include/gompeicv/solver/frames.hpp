#pragma once

#include <Eigen/Geometry>
#include <array>

namespace gompeicv::solver {

// Turns a point in OpenCV's camera frame (x right, y down, z out of the lens) into the same
// point in WPILib's (x out of the lens, y left, z up). Nothing else converts between them.
//
// For a camera mount given in WPILib's convention:
//   robotFromCamera = robotFromWpilibCamera * wpilibCameraFromOpenCvCamera()
Eigen::Isometry3d wpilibCameraFromOpenCvCamera();

// The corners of a tag's black square in the field's frame: top-left, top-right,
// bottom-right, bottom-left, as you read the tag. The tag's x axis points out of its face,
// and size is the width of the black square, in metres.
std::array<Eigen::Vector3d, 4> tagCorners(const Eigen::Isometry3d& fieldFromTag, double size);

}  // namespace gompeicv::solver
