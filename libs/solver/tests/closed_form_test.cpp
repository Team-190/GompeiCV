#include "gompeicv/solver/closed_form.hpp"

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include "scene.hpp"
#include "solver_scenes.hpp"

namespace gompeicv::solver {
namespace {

constexpr double kPi = std::numbers::pi;

constexpr std::array kEverySolver{ClosedForm::IppeSquare, ClosedForm::Ippe, ClosedForm::Sqpnp};

using Poses = std::vector<Eigen::Isometry3d>;
using Answer = std::variant<Poses, FailureReason>;

// Metres plus radians, which is fine for asking whether two poses are the same.
double difference(const Eigen::Isometry3d& a, const Eigen::Isometry3d& b) {
  const Eigen::Isometry3d change = a.inverse() * b;
  return change.translation().norm() + Eigen::AngleAxisd(change.linear()).angle();
}

// How far the nearest of the poses is from the truth, or infinity if there are none.
double nearest(const Answer& answer, const Eigen::Isometry3d& truth) {
  double best = std::numeric_limits<double>::infinity();
  if (const auto* poses = std::get_if<Poses>(&answer)) {
    for (const Eigen::Isometry3d& pose : *poses) {
      best = std::min(best, difference(pose, truth));
    }
  }
  return best;
}

void expectFailure(const Answer& answer, const FailureReason reason) {
  ASSERT_TRUE(std::holds_alternative<FailureReason>(answer));
  EXPECT_EQ(std::get<FailureReason>(answer), reason);
}

// Calls check with a view and the true fieldFromCamera, for both lenses, every mount and
// every robot pose.
void inEverySituation(
    const std::vector<scene::Tag>& tags,
    const std::function<void(const CameraView&, const Eigen::Isometry3d&)>& check) {
  for (const Lens& lens : lenses()) {
    for (const Mount& mount : mounts()) {
      const std::vector<scene::Pose> robots = robotPoses();
      for (std::size_t i = 0; i < robots.size(); ++i) {
        SCOPED_TRACE(lens.name + " lens, " + mount.name + ", robot " + std::to_string(i));
        const scene::Camera camera = cameraOf(lens, mount);
        const CameraView view = viewOf(camera, scene::look(robots[i], camera, tags));
        ASSERT_FALSE(view.tags.empty());
        check(view, isometry(robots[i]) * view.robotFromCamera);
      }
    }
  }
}

CameraView withTags(CameraView view, const std::vector<TagObservation>& tags) {
  view.tags = tags;
  return view;
}

// 2 m in front of the field's origin, facing it, turned a little so that it can flip.
scene::Tag tagAhead(const int id, const double y) {
  return {.id = id, .size = 0.165, .onField = {.x = 2.0, .y = y, .z = 0.5, .yaw = kPi + 0.35}};
}

scene::Camera simpleCamera() {
  return {.onRobot = {.z = 0.5},
          .intrinsics = {.fx = 900.0, .fy = 900.0, .cx = 640.0, .cy = 400.0, .distortion = {}},
          .width = 1280,
          .height = 800};
}

CameraView simpleView(const std::vector<scene::Tag>& tags) {
  return viewOf(simpleCamera(), scene::look({}, simpleCamera(), tags));
}

TEST(ClosedForm, FindsThePoseFromAnyTag) {
  const TagMap map = mapOf(ringOfTags());
  inEverySituation(ringOfTags(), [&](const CameraView& view, const Eigen::Isometry3d& truth) {
    for (const ClosedForm solver : kEverySolver) {
      for (const TagObservation& tag : view.tags) {
        EXPECT_LT(nearest(solveClosedForm(solver, withTags(view, {tag}), map), truth), 1e-4)
            << "solver " << static_cast<int>(solver) << ", tag " << tag.id;
      }
    }
  });
}

TEST(ClosedForm, FindsThePoseFromPerfectCornersOfAnUprightTag) {
  // What a simulator gives: a level camera, or one mounted exactly on its side or upside down.
  // OpenCV's IPPE_SQUARE gets some of these wrong, and its IPPE returns NaN for others.
  for (const double roll : {0.0, kPi / 2, kPi, -kPi / 2}) {
    for (int step = -10; step <= 10; ++step) {
      const double yaw = 0.1 * step;
      SCOPED_TRACE("roll " + std::to_string(roll) + ", yaw " + std::to_string(yaw));
      scene::Tag tag = tagAhead(1, 0.2);
      tag.onField.yaw = kPi + yaw;
      scene::Camera camera = simpleCamera();
      camera.onRobot.roll = roll;
      const CameraView view = viewOf(camera, scene::look({}, camera, std::array{tag}));
      for (const ClosedForm solver : kEverySolver) {
        EXPECT_LT(nearest(solveClosedForm(solver, view, mapOf({tag})), view.robotFromCamera), 1e-4)
            << "solver " << static_cast<int>(solver);
      }
    }
  }
}

TEST(ClosedForm, IppeFindsThePoseFromEveryTagOnAWall) {
  const TagMap map = mapOf(wallsOfTags());
  inEverySituation(wallsOfTags(), [&](const CameraView& view, const Eigen::Isometry3d& truth) {
    std::map<int, std::vector<TagObservation>> walls;
    for (const TagObservation& tag : view.tags) {
      walls[tag.id / 10].push_back(tag);
    }
    std::size_t most = 0;
    for (const auto& [wall, tags] : walls) {
      most = std::max(most, tags.size());
      EXPECT_LT(nearest(solveClosedForm(ClosedForm::Ippe, withTags(view, tags), map), truth), 1e-4)
          << "wall " << wall;
    }
    EXPECT_GE(most, 2U);
  });
}

TEST(ClosedForm, SqpnpFindsThePoseFromEveryTag) {
  for (const std::vector<scene::Tag>& tags : {ringOfTags(), wallsOfTags()}) {
    const TagMap map = mapOf(tags);
    inEverySituation(tags, [&](const CameraView& view, const Eigen::Isometry3d& truth) {
      EXPECT_LT(nearest(solveClosedForm(ClosedForm::Sqpnp, view, map), truth), 1e-4);
    });
  }
}

TEST(ClosedForm, IppeReturnsBothWaysATagCanFlip) {
  // Turned 20 degrees and 3 m away, with a little noise.
  scene::Tag tag = tagAhead(1, 0.0);
  tag.onField.x = 3.0;
  std::vector<scene::SeenTag> seen = scene::look({}, simpleCamera(), std::array{tag});
  scene::addNoise(seen, 0.1, 190);
  const CameraView view = viewOf(simpleCamera(), seen);
  const Eigen::Isometry3d truth = view.robotFromCamera;

  for (const ClosedForm solver : {ClosedForm::IppeSquare, ClosedForm::Ippe}) {
    const Answer answer = solveClosedForm(solver, view, mapOf({tag}));
    ASSERT_TRUE(std::holds_alternative<Poses>(answer));
    const auto& poses = std::get<Poses>(answer);
    ASSERT_EQ(poses.size(), 2U);
    EXPECT_LT(nearest(answer, truth), 0.2);
    // About twice the 20 degrees apart.
    EXPECT_GT(difference(poses[0], poses[1]), 0.5);
  }
}

TEST(ClosedForm, IppeAllowsTagsAFewMillimetresOffTheWall) {
  scene::Tag proud = tagAhead(2, 0.4);
  proud.onField.x -= 0.004;
  std::vector<scene::Tag> tags{tagAhead(1, -0.4), proud};
  tags[0].onField.yaw = tags[1].onField.yaw = kPi;
  const CameraView view = simpleView(tags);
  // Not exact, because the tags are treated as if they were on the plane.
  EXPECT_LT(nearest(solveClosedForm(ClosedForm::Ippe, view, mapOf(tags)), view.robotFromCamera),
            0.05);
}

TEST(ClosedForm, IppeRefusesTagsOnDifferentPlanes) {
  const std::vector<scene::Tag> tags{tagAhead(1, -0.4), tagAhead(2, 0.4)};
  expectFailure(solveClosedForm(ClosedForm::Ippe, simpleView(tags), mapOf(tags)),
                FailureReason::BadInput);
}

TEST(ClosedForm, IppeSquareRefusesSeveralTags) {
  const std::vector<scene::Tag> tags{tagAhead(1, -0.4), tagAhead(2, 0.0), tagAhead(3, 0.4)};
  expectFailure(solveClosedForm(ClosedForm::IppeSquare, simpleView(tags), mapOf(tags)),
                FailureReason::BadInput);
}

TEST(ClosedForm, IgnoresTagsItCantUse) {
  const std::vector<scene::Tag> tags{tagAhead(1, -0.4), tagAhead(2, 0.0), tagAhead(3, 0.4)};
  CameraView view = simpleView(tags);
  view.tags[0].id = 99;
  view.tags[1].corners[2].x() = std::numeric_limits<double>::quiet_NaN();
  for (const ClosedForm solver : kEverySolver) {
    EXPECT_LT(nearest(solveClosedForm(solver, view, mapOf(tags)), view.robotFromCamera), 1e-4);
  }
}

TEST(ClosedForm, SaysWhenThereAreNoTagsToUse) {
  const std::vector<scene::Tag> tags{tagAhead(1, 0.0)};
  const CameraView view = simpleView(tags);
  for (const ClosedForm solver : kEverySolver) {
    expectFailure(solveClosedForm(solver, withTags(view, {}), mapOf(tags)),
                  FailureReason::NotEnoughMeasurements);
    expectFailure(solveClosedForm(solver, view, {}), FailureReason::NotEnoughMeasurements);
  }
}

TEST(ClosedForm, RefusesATagWithNoSize) {
  const std::vector<scene::Tag> tags{tagAhead(1, 0.0)};
  const CameraView view = simpleView(tags);
  for (const double size : {0.0, -0.165, std::numeric_limits<double>::quiet_NaN()}) {
    TagMap map = mapOf(tags);
    map[1].size = size;
    expectFailure(solveClosedForm(ClosedForm::Sqpnp, view, map), FailureReason::BadInput);
  }
}

TEST(ClosedForm, SaysWhenTheCornersFixNothing) {
  const std::vector<scene::Tag> tags{tagAhead(1, 0.0)};
  CameraView view = simpleView(tags);
  view.tags[0].corners.fill(Eigen::Vector2d(700, 420));
  for (const ClosedForm solver : kEverySolver) {
    expectFailure(solveClosedForm(solver, view, mapOf(tags)), FailureReason::NotEnoughInformation);
  }
}

TEST(ClosedForm, SaysWhenEveryPosePutsATagBehindTheCamera) {
  // Tags from all the way round the robot, claimed to be in one picture.
  const std::vector<scene::Tag> tags = ringOfTags();
  CameraView view = simpleView({tagAhead(1, 0.0)});
  const TagObservation seen = view.tags.at(0);
  view.tags.clear();
  for (const scene::Tag& tag : tags) {
    TagObservation observation = seen;
    observation.id = tag.id;
    for (Eigen::Vector2d& corner : observation.corners) {
      corner += Eigen::Vector2d((37 * (tag.id % 5)) - 80, (53 * (tag.id % 3)) - 50);
    }
    view.tags.push_back(observation);
  }
  expectFailure(solveClosedForm(ClosedForm::Sqpnp, view, mapOf(tags)), FailureReason::BehindCamera);
}

}  // namespace
}  // namespace gompeicv::solver
