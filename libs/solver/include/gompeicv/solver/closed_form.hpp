#pragma once

#include <Eigen/Geometry>
#include <variant>
#include <vector>

#include "gompeicv/solver/observations.hpp"
#include "gompeicv/solver/result.hpp"
#include "gompeicv/solver/tag_map.hpp"

namespace gompeicv::solver {

// Finds fieldFromCamera directly from the corners, with no starting guess and no uncertainty.
// These are starting poses for refinement. The camera's frame is OpenCV's.
//
// A pose that can flip comes back twice, best first. Poses that put a corner behind the lens
// are left out. So are tags that aren't in the map, and tags with a corner whose direction
// can't be found, such as NaN or a pixel further out than the lens model reaches.
//
// IppeSquare gives the same answers as OpenCV's IPPE_SQUARE, to rounding, but runs its general
// IPPE. OpenCV's square version loses the pose when a level camera sees perfect corners of an
// upright tag, as in a simulator.
//
// What each solver needs is with ClosedForm. It's BadInput to give IppeSquare more than one
// usable tag, or Ippe tags that aren't on one plane.
std::variant<std::vector<Eigen::Isometry3d>, FailureReason> solveClosedForm(ClosedForm solver,
                                                                            const CameraView& view,
                                                                            const TagMap& map);

}  // namespace gompeicv::solver
