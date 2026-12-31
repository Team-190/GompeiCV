#pragma once

#include <Eigen/Core>
#include <cstdint>
#include <span>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/solver/solver.hpp"

// Corners-only test data: what a camera with known intrinsics would see of a board,
// so a fit can be compared with the true answer.
namespace gompeicv::lens {

struct ImageSize {
  int width = 0;
  int height = 0;
};

// A 12 by 8 grid, 3 cm apart, with its middle at the origin.
std::vector<Eigen::Vector3d> boardCorners();

// 20 poses that put the board's middle all over the picture, tilted a different way each
// time. The same camera always gets the same poses.
std::vector<BoardPose> tiltedPoses(const Intrinsics& intrinsics, ImageSize size);

// Poses with the board parallel to the sensor, at different places and distances. They
// can't separate the focal length from the distance.
std::vector<BoardPose> faceOnPoses();

// One view per pose, with only the corners that land inside the picture.
std::vector<BoardView> viewsOf(const Intrinsics& intrinsics, std::span<const BoardPose> poses,
                               ImageSize size);

// Moves every pixel by Gaussian noise, sigma pixels in x and in y. The same seed gives the
// same noise on every platform.
void addNoise(std::vector<BoardView>& views, double sigma, std::uint32_t seed);

// How far apart two cameras put the same directions, in pixels: RMS over a grid that covers
// the picture. The rotation between the cameras that makes it smallest is taken out first,
// because a pose found later absorbs it (docs/CALIBRATION.md, expected mapping error).
double mappingError(const Intrinsics& truth, const Intrinsics& estimate, ImageSize size);

}  // namespace gompeicv::lens
