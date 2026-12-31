#pragma once

#include <Eigen/Core>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"

// Test scenes: the tag corners a camera on a robot would see, worked out from poses we
// chose, so a solver's answer can be compared with the true one.
//
// This must not include anything from gompeicv/solver/. If it shared the library's frame
// conversions, a mistake in them would cancel itself out (docs/TESTING.md, principle 4).
namespace gompeicv::solver::scene {

// Where something is, in WPILib's convention: x forward, y left and z up, in metres.
// Angles are in radians, about the parent's fixed axes: roll about x, then pitch about y,
// then yaw about z. Positive pitch is nose down.
struct Pose {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double roll = 0.0;
  double pitch = 0.0;
  double yaw = 0.0;
};

// A tag on the field. Its x axis points out of its face.
struct Tag {
  int id = 0;
  double size = 0.0;  // across the black square, in metres
  Pose onField;
};

// A camera on the robot. onRobot is WPILib's camera frame, with x out of the lens.
struct Camera {
  Pose onRobot;
  gompeicv::lens::Intrinsics intrinsics;
  int width = 0;  // the picture, in pixels
  int height = 0;
};

struct SeenTag {
  int id = 0;
  // Top-left, top-right, bottom-right, bottom-left, as you read the tag. In pixels.
  std::array<Eigen::Vector2d, 4> corners{};
};

// The tags whose four corners all land in the picture, in the order given. It doesn't check
// that a tag faces the camera, or that nothing is in the way.
std::vector<SeenTag> look(const Pose& robotOnField, const Camera& camera,
                          std::span<const Tag> tags);

// Moves every corner by Gaussian noise, sigma pixels in x and in y. The same seed gives the
// same noise on every platform.
void addNoise(std::vector<SeenTag>& tags, double sigma, std::uint32_t seed);

}  // namespace gompeicv::solver::scene
