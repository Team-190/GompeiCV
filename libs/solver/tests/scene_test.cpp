// The generator's answers against scenes worked out by hand.
#include "scene.hpp"

#include <gtest/gtest.h>

#include <Eigen/Core>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace gompeicv::solver::scene {
namespace {

constexpr double kPi = std::numbers::pi;

using Corners = std::array<Eigen::Vector2d, 4>;

// The camera ends up at (1.25, 2, 0.5), looking along the field's x.
const Pose kRobot{.x = 1.0, .y = 2.0};
const Pose kMount{.x = 0.25, .z = 0.5};

// Facing the robot. Its middle is 2 m ahead of the camera, 0.3 m left and 0.1 m up.
const Tag kTag{.id = 7, .size = 0.2, .onField = {.x = 3.25, .y = 2.3, .z = 0.6, .yaw = kPi}};

// The tag's left edge is 0.4 m left of the camera and its right edge 0.2 m, so x is
// 320 - 600 * 0.4 / 2 = 200 and 260. Its top is 0.2 m up and its bottom level with the
// camera, so y is 240 - 600 * 0.2 / 2 = 180 and 240.
const Corners kCorners{{{200, 180}, {260, 180}, {260, 240}, {200, 240}}};

Camera cameraAt(const Pose& onRobot) {
  return {.onRobot = onRobot,
          .intrinsics = {.fx = 600.0, .fy = 600.0, .cx = 320.0, .cy = 240.0, .distortion = {}},
          .width = 640,
          .height = 480};
}

void expectCorners(const std::vector<SeenTag>& seen, const Corners& expected) {
  ASSERT_EQ(seen.size(), 1U);
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_NEAR((seen[0].corners[i] - expected[i]).norm(), 0.0, 1e-9)
        << "corner " << i << " is at " << seen[0].corners[i].transpose();
  }
}

// The same thing after the whole field turns counterclockwise about its origin.
Pose turned(Pose pose, const double angle) {
  const double x = pose.x;
  pose.x = (std::cos(angle) * x) - (std::sin(angle) * pose.y);
  pose.y = (std::sin(angle) * x) + (std::cos(angle) * pose.y);
  pose.yaw += angle;
  return pose;
}

TEST(Scene, MatchesASceneWorkedOutByHand) {
  const std::vector<SeenTag> seen = look(kRobot, cameraAt(kMount), std::array{kTag});
  expectCorners(seen, kCorners);
  EXPECT_EQ(seen[0].id, 7);
}

TEST(Scene, LooksTheSameWhicheverWayTheFieldIsTurned) {
  for (const double degrees : {90.0, 180.0, 270.0, 37.0}) {
    SCOPED_TRACE(degrees);
    const double angle = degrees * kPi / 180;
    Tag tag = kTag;
    tag.onField = turned(tag.onField, angle);
    expectCorners(look(turned(kRobot, angle), cameraAt(kMount), std::array{tag}), kCorners);
  }
}

TEST(Scene, TurnsTheMountWithTheRobot) {
  // The robot faces the field's y, so a camera on its right side, facing right, looks along
  // the field's x. This one is at (1.25, 2, 0.5) too.
  const Pose robot{.x = 1.0, .y = 2.0, .yaw = kPi / 2};
  const Pose mount{.y = -0.25, .z = 0.5, .yaw = -kPi / 2};
  expectCorners(look(robot, cameraAt(mount), std::array{kTag}), kCorners);
}

TEST(Scene, SeesTheCeilingWithACameraPointingUp) {
  // Nose up is negative pitch. The top of the picture is then towards the robot's back.
  const Pose mount{.x = 0.25, .z = 0.5, .pitch = -kPi / 2};
  // Facing down, 2 m above the camera, 0.2 m ahead of it and 0.3 m left. The top of the tag
  // is towards the field's x, so it's upside down in the picture.
  const Tag tag{.id = 7, .size = 0.2, .onField = {.x = 1.45, .y = 2.3, .z = 2.5, .pitch = kPi / 2}};
  expectCorners(look(kRobot, cameraAt(mount), std::array{tag}),
                {{{260, 330}, {200, 330}, {200, 270}, {260, 270}}});
}

TEST(Scene, RollsThePictureTheOtherWay) {
  // Positive roll lifts the camera's left side, so its left points up and its top points
  // right. The tag's top-left corner, 0.4 m left and 0.2 m up, is 0.2 m to the camera's left
  // and 0.4 m below it.
  const Pose mount{.x = 0.25, .z = 0.5, .roll = kPi / 2};
  expectCorners(look(kRobot, cameraAt(mount), std::array{kTag}),
                {{{260, 360}, {260, 300}, {320, 300}, {320, 360}}});
}

TEST(Scene, LeavesOutTagsBehindTheCamera) {
  Tag tag = kTag;
  tag.onField.x = -0.75;
  EXPECT_TRUE(look(kRobot, cameraAt(kMount), std::array{tag}).empty());
}

TEST(Scene, LeavesOutTagsPartlyOutsideThePicture) {
  // Each is moved so that two corners are inside and two are past one edge.
  Tag left = kTag;
  left.onField.y = 2.0 + (320.0 / 300.0);
  Tag right = kTag;
  right.onField.y = 2.0 - (320.0 / 300.0);
  Tag above = kTag;
  above.onField.z = 0.5 + (240.0 / 300.0);
  Tag below = kTag;
  below.onField.z = 0.5 - (240.0 / 300.0);
  EXPECT_TRUE(look(kRobot, cameraAt(kMount), std::array{left, right, above, below}).empty());
}

TEST(Scene, KeepsTheOrderOfTheTagsItSees) {
  Tag hidden = kTag;
  hidden.id = 1;
  hidden.onField.x = -0.75;
  Tag second = kTag;
  second.id = 3;
  second.onField.y = 1.7;
  const std::vector<SeenTag> seen =
      look(kRobot, cameraAt(kMount), std::array{kTag, hidden, second});
  ASSERT_EQ(seen.size(), 2U);
  EXPECT_EQ(seen[0].id, 7);
  EXPECT_EQ(seen[1].id, 3);
}

TEST(SceneNoise, RepeatsWithTheSameSeedOnly) {
  const std::vector<SeenTag> clean(3);
  std::vector<SeenTag> first = clean;
  std::vector<SeenTag> same = clean;
  std::vector<SeenTag> other = clean;
  addNoise(first, 0.5, 190);
  addNoise(same, 0.5, 190);
  addNoise(other, 0.5, 191);
  EXPECT_EQ(first[2].corners, same[2].corners);
  EXPECT_NE(first[2].corners, other[2].corners);
}

TEST(SceneNoise, HasTheSpreadAskedFor) {
  SeenTag still;
  still.corners.fill(Eigen::Vector2d(100.0, 50.0));
  std::vector<SeenTag> tags(5000, still);
  addNoise(tags, 0.5, 190);

  // 20,000 corners. The limits are about 5 standard errors.
  Eigen::Vector2d sum = Eigen::Vector2d::Zero();
  Eigen::Vector2d squares = Eigen::Vector2d::Zero();
  double product = 0.0;
  for (const SeenTag& tag : tags) {
    for (const Eigen::Vector2d& corner : tag.corners) {
      const Eigen::Vector2d error = corner - Eigen::Vector2d(100.0, 50.0);
      sum += error;
      squares += error.cwiseAbs2();
      product += error.x() * error.y();
    }
  }
  const double count = 4.0 * static_cast<double>(tags.size());
  EXPECT_NEAR(sum.x() / count, 0.0, 0.018);
  EXPECT_NEAR(sum.y() / count, 0.0, 0.018);
  EXPECT_NEAR(std::sqrt(squares.x() / count), 0.5, 0.0125);
  EXPECT_NEAR(std::sqrt(squares.y() / count), 0.5, 0.0125);
  EXPECT_NEAR(product / count, 0.0, 0.009);
}

}  // namespace
}  // namespace gompeicv::solver::scene
