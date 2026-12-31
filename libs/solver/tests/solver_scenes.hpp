#pragma once

#include <Eigen/Geometry>
#include <string>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/solver/observations.hpp"
#include "gompeicv/solver/tag_map.hpp"
#include "scene.hpp"

// Generated scenes as the library's own types, and the situations every solver is tried in
// (docs/TESTING.md).
namespace gompeicv::solver {

Eigen::Isometry3d isometry(const scene::Pose& pose);
TagMap mapOf(const std::vector<scene::Tag>& tags);
CameraView viewOf(const scene::Camera& camera, const std::vector<scene::SeenTag>& seen);

// Twelve tags in a circle, 3 m from the field's origin and facing it, each at its own height
// and tilted its own way.
std::vector<scene::Tag> ringOfTags();

// Four walls, 3 m from the field's origin, with five upright tags on each. The ids are 10 to
// 14 on the first wall, 20 to 24 on the second, and so on.
std::vector<scene::Tag> wallsOfTags();

struct Lens {
  std::string name;
  gompeicv::lens::Intrinsics intrinsics;
};

// Both models, strongly distorted.
std::vector<Lens> lenses();

struct Mount {
  std::string name;
  scene::Pose onRobot;
};

// Forwards, backwards, sideways, pitched and rolled.
std::vector<Mount> mounts();

// Near the field's origin: facing 0, 90, 180 and 270 degrees, an odd angle, and tipped.
std::vector<scene::Pose> robotPoses();

// 640 by 480 pixels.
scene::Camera cameraOf(const Lens& lens, const Mount& mount);

}  // namespace gompeicv::solver
