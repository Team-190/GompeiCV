#include "scene.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <random>

#include "gompeicv/lens/lens.hpp"

namespace gompeicv::solver::scene {
namespace {

// Something's origin and the directions of its x, y and z axes, all in the field's frame.
struct Axes {
  Eigen::Vector3d origin = Eigen::Vector3d::Zero();
  Eigen::Vector3d forward = Eigen::Vector3d::UnitX();
  Eigen::Vector3d left = Eigen::Vector3d::UnitY();
  Eigen::Vector3d up = Eigen::Vector3d::UnitZ();
};

// The field direction that is `direction` when measured along the parent's axes.
Eigen::Vector3d along(const Axes& parent, const Eigen::Vector3d& direction) {
  return (direction.x() * parent.forward) + (direction.y() * parent.left) +
         (direction.z() * parent.up);
}

// The trigonometry is written out, not taken from Eigen's rotations, because the library
// and its tests use those.
Axes place(const Axes& parent, const Pose& pose) {
  const double sr = std::sin(pose.roll);
  const double cr = std::cos(pose.roll);
  const double sp = std::sin(pose.pitch);
  const double cp = std::cos(pose.pitch);
  const double sy = std::sin(pose.yaw);
  const double cy = std::cos(pose.yaw);
  return {
      .origin = parent.origin + along(parent, {pose.x, pose.y, pose.z}),
      .forward = along(parent, {cy * cp, sy * cp, -sp}),
      .left = along(parent, {(cy * sp * sr) - (sy * cr), (sy * sp * sr) + (cy * cr), cp * sr}),
      .up = along(parent, {(cy * sp * cr) + (sy * sr), (sy * sp * cr) - (cy * sr), cp * cr}),
  };
}

// Facing a tag, its y axis points to your right.
std::array<Eigen::Vector3d, 4> cornersOnField(const Tag& tag) {
  const Axes axes = place(Axes{}, tag.onField);
  const Eigen::Vector3d right = axes.left * (tag.size / 2);
  const Eigen::Vector3d up = axes.up * (tag.size / 2);
  return {axes.origin - right + up, axes.origin + right + up, axes.origin + right - up,
          axes.origin - right - up};
}

bool isInside(const Eigen::Vector2d& pixel, const Camera& camera) {
  // Whole numbers are pixel centres, so the picture reaches half a pixel past them.
  return pixel.x() >= -0.5 && pixel.x() <= camera.width - 0.5 && pixel.y() >= -0.5 &&
         pixel.y() <= camera.height - 0.5;
}

}  // namespace

std::vector<SeenTag> look(const Pose& robotOnField, const Camera& camera,
                          const std::span<const Tag> tags) {
  const Axes lens = place(place(Axes{}, robotOnField), camera.onRobot);
  std::vector<SeenTag> seen;
  for (const Tag& tag : tags) {
    // How far right of, below and in front of the lens each corner is.
    std::vector<Eigen::Vector3d> points;
    for (const Eigen::Vector3d& corner : cornersOnField(tag)) {
      const Eigen::Vector3d offset = corner - lens.origin;
      points.emplace_back(-offset.dot(lens.left), -offset.dot(lens.up), offset.dot(lens.forward));
    }

    const std::vector<std::optional<Eigen::Vector2d>> pixels =
        gompeicv::lens::project(camera.intrinsics, gompeicv::lens::BoardPose{}, points);
    SeenTag result{.id = tag.id};
    std::size_t inside = 0;
    for (std::size_t i = 0; i < result.corners.size(); ++i) {
      const std::optional<Eigen::Vector2d>& pixel = pixels[i];
      if (pixel.has_value() && isInside(*pixel, camera)) {
        result.corners[i] = *pixel;
        ++inside;
      }
    }
    if (inside == result.corners.size()) {
      seen.push_back(result);
    }
  }
  return seen;
}

void addNoise(std::vector<SeenTag>& tags, const double sigma, const std::uint32_t seed) {
  // std::normal_distribution gives different numbers with different standard libraries, so
  // this is the Box-Muller transform, as in Lens' tests.
  std::mt19937 random(seed);
  const auto uniform = [&random] { return (static_cast<double>(random()) + 0.5) / 4294967296.0; };
  for (SeenTag& tag : tags) {
    for (Eigen::Vector2d& corner : tag.corners) {
      const double radius = sigma * std::sqrt(-2 * std::log(uniform()));
      const double angle = 2 * std::numbers::pi * uniform();
      corner += radius * Eigen::Vector2d(std::cos(angle), std::sin(angle));
    }
  }
}

}  // namespace gompeicv::solver::scene
