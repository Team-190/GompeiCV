#include "solver_scenes.hpp"

#include <cmath>
#include <numbers>

#include "gompeicv/solver/frames.hpp"

namespace gompeicv::solver {
namespace {

constexpr double kPi = std::numbers::pi;

}  // namespace

Eigen::Isometry3d isometry(const scene::Pose& pose) {
  Eigen::Isometry3d result = Eigen::Isometry3d::Identity();
  result.translate(Eigen::Vector3d(pose.x, pose.y, pose.z));
  result.rotate(Eigen::AngleAxisd(pose.yaw, Eigen::Vector3d::UnitZ()));
  result.rotate(Eigen::AngleAxisd(pose.pitch, Eigen::Vector3d::UnitY()));
  result.rotate(Eigen::AngleAxisd(pose.roll, Eigen::Vector3d::UnitX()));
  return result;
}

TagMap mapOf(const std::vector<scene::Tag>& tags) {
  TagMap map;
  for (const scene::Tag& tag : tags) {
    MappedTag mapped;
    mapped.fieldFromTag = isometry(tag.onField);
    mapped.size = tag.size;
    map[tag.id] = mapped;
  }
  return map;
}

CameraView viewOf(const scene::Camera& camera, const std::vector<scene::SeenTag>& seen) {
  CameraView view;
  view.intrinsics = camera.intrinsics;
  view.robotFromCamera = isometry(camera.onRobot) * wpilibCameraFromOpenCvCamera();
  for (const scene::SeenTag& tag : seen) {
    TagObservation observation;
    observation.id = tag.id;
    observation.corners = tag.corners;
    view.tags.push_back(observation);
  }
  return view;
}

std::vector<scene::Tag> ringOfTags() {
  std::vector<scene::Tag> tags;
  for (int i = 0; i < 12; ++i) {
    const double angle = i * kPi / 6;
    tags.push_back({.id = i + 1,
                    .size = 0.15 + (0.01 * i),
                    .onField = {.x = 3 * std::cos(angle),
                                .y = 3 * std::sin(angle),
                                .z = 0.6 + (0.1 * (i % 3)),
                                .roll = 0.05 * (i % 4),
                                .pitch = 0.1 * (i % 5),
                                .yaw = angle + kPi}});
  }
  return tags;
}

std::vector<scene::Tag> wallsOfTags() {
  std::vector<scene::Tag> tags;
  for (int wall = 0; wall < 4; ++wall) {
    const double angle = wall * kPi / 2;
    for (int i = 0; i < 5; ++i) {
      const double along = i - 2.0;
      tags.push_back({.id = (10 * (wall + 1)) + i,
                      .size = 0.165,
                      .onField = {.x = (3 * std::cos(angle)) - (along * std::sin(angle)),
                                  .y = (3 * std::sin(angle)) + (along * std::cos(angle)),
                                  .z = 0.6 + (0.3 * (i % 3)),
                                  .yaw = angle + kPi}});
    }
  }
  return tags;
}

std::vector<Lens> lenses() {
  return {
      {.name = "OpenCV",
       .intrinsics = {.fx = 400.0,
                      .fy = 410.0,
                      .cx = 325.0,
                      .cy = 236.0,
                      .distortion =
                          gompeicv::lens::OpenCVDistortion{
                              .k1 = -0.3, .k2 = 0.1, .p1 = 0.002, .p2 = -0.001}}},
      {.name = "fisheye",
       .intrinsics = {.fx = 300.0,
                      .fy = 305.0,
                      .cx = 325.0,
                      .cy = 236.0,
                      .distortion =
                          gompeicv::lens::FisheyeDistortion{
                              .k1 = -0.05, .k2 = 0.01, .k3 = -0.003, .k4 = 0.0005}}},
  };
}

std::vector<Mount> mounts() {
  return {
      {.name = "forwards", .onRobot = {.x = 0.3, .y = 0.1, .z = 0.5}},
      {.name = "backwards", .onRobot = {.x = -0.3, .y = 0.1, .z = 0.5, .yaw = kPi}},
      {.name = "sideways", .onRobot = {.x = 0.1, .y = 0.3, .z = 0.5, .yaw = kPi / 2}},
      {.name = "pitched", .onRobot = {.x = 0.3, .z = 0.4, .pitch = -0.3, .yaw = 0.4}},
      {.name = "rolled", .onRobot = {.x = 0.3, .z = 0.5, .roll = 0.5, .pitch = 0.1}},
  };
}

std::vector<scene::Pose> robotPoses() {
  return {
      {.x = 0.2, .y = -0.3},
      {.x = 0.2, .y = -0.3, .yaw = kPi / 2},
      {.x = 0.2, .y = -0.3, .yaw = kPi},
      {.x = 0.2, .y = -0.3, .yaw = -kPi / 2},
      {.x = 0.2, .y = -0.3, .yaw = 0.7},
      {.x = 0.2, .y = -0.3, .z = 0.05, .roll = 0.1, .pitch = -0.15, .yaw = 2.5},
  };
}

scene::Camera cameraOf(const Lens& lens, const Mount& mount) {
  return {.onRobot = mount.onRobot, .intrinsics = lens.intrinsics, .width = 640, .height = 480};
}

}  // namespace gompeicv::solver
