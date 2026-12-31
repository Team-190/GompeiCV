// The library's frame conversions and input types against the scene generator, which works
// its corners out separately. If the two disagree, one of them has its axes mixed up.
#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "gompeicv/lens/lens.hpp"
#include "gompeicv/solver/frames.hpp"
#include "gompeicv/solver/observations.hpp"
#include "gompeicv/solver/tag_map.hpp"
#include "scene.hpp"
#include "solver_scenes.hpp"

namespace gompeicv::solver {
namespace {

// Every observed corner must be where the library's conversions put it.
void expectAgreement(const CameraView& view, const TagMap& map,
                     const Eigen::Isometry3d& fieldFromRobot) {
  const Eigen::Isometry3d cameraFromField = (fieldFromRobot * view.robotFromCamera).inverse();
  for (const TagObservation& tag : view.tags) {
    const MappedTag& mapped = map.at(tag.id);
    std::vector<Eigen::Vector3d> points;
    for (const Eigen::Vector3d& corner : tagCorners(mapped.fieldFromTag, mapped.size)) {
      points.emplace_back(cameraFromField * corner);
    }
    const std::vector<std::optional<Eigen::Vector2d>> pixels =
        gompeicv::lens::project(view.intrinsics, gompeicv::lens::BoardPose{}, points);
    for (std::size_t i = 0; i < tag.corners.size(); ++i) {
      const Eigen::Vector2d pixel = pixels[i].value_or(Eigen::Vector2d(-1e6, -1e6));
      EXPECT_NEAR((pixel - tag.corners[i]).norm(), 0.0, 1e-6)
          << "tag " << tag.id << ", corner " << i;
    }
  }
}

TEST(Inputs, AgreeWithTheSceneGenerator) {
  const std::vector<scene::Tag> tags = ringOfTags();
  const TagMap map = mapOf(tags);
  const std::vector<scene::Pose> robots = robotPoses();
  for (const Lens& lens : lenses()) {
    for (const Mount& mount : mounts()) {
      for (std::size_t i = 0; i < robots.size(); ++i) {
        SCOPED_TRACE(lens.name + " lens, " + mount.name + ", robot " + std::to_string(i));
        const scene::Camera camera = cameraOf(lens, mount);
        const CameraView view = viewOf(camera, scene::look(robots[i], camera, tags));
        ASSERT_FALSE(view.tags.empty());
        expectAgreement(view, map, isometry(robots[i]));
      }
    }
  }
}

TEST(Inputs, StartWithNothingKnown) {
  const RobotPrior prior;
  EXPECT_FALSE(prior.heading.has_value());
  EXPECT_FALSE(prior.roll.has_value());
  EXPECT_FALSE(prior.pitch.has_value());
  EXPECT_FALSE(prior.height.has_value());
  EXPECT_FALSE(prior.pose.has_value());
  EXPECT_FALSE(MappedTag{}.covariance.has_value());
  EXPECT_FALSE(CameraView{}.robotFromCameraCovariance.has_value());
}

}  // namespace
}  // namespace gompeicv::solver
