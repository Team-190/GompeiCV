#pragma once

#include <Eigen/Core>
#include <optional>
#include <span>

#include "gompeicv/lens/intrinsics.hpp"

namespace gompeicv::lens {

// Whether the lens model makes sense over the whole picture. directions are what unproject
// gives for pixels spread over the picture, edges included.
//
// The rational model divides by 1 + k4 r^2 + k5 r^4 + k6 r^6. A fit can put a zero of that
// inside the picture, between the corners it was given, and still match all of them. The
// pixels around it are then wrong by any amount.
//
// Always true for fisheye, which doesn't divide, and can have pixels that see nothing.
bool reachesWholePicture(const Intrinsics& intrinsics,
                         std::span<const std::optional<Eigen::Vector3d>> directions);

}  // namespace gompeicv::lens
