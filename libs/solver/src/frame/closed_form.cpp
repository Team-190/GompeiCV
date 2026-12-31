#include "gompeicv/solver/closed_form.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <opencv2/calib3d.hpp>
#include <optional>

#include "frame/plane.hpp"
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/solver/frames.hpp"

namespace gompeicv::solver {
namespace {

constexpr std::size_t kCornersPerTag = 4;

// Corners on the field, and the direction the camera saw each one in: (x/z, y/z).
struct Matches {
  std::vector<Eigen::Vector3d> points;
  std::vector<Eigen::Vector2d> directions;
};

std::variant<Matches, FailureReason> match(const CameraView& view, const TagMap& map) {
  Matches matches;
  for (const TagObservation& observation : view.tags) {
    const auto mapped = map.find(observation.id);
    if (mapped == map.end()) {
      continue;
    }
    const MappedTag& tag = mapped->second;
    // Written so that NaN fails too.
    if (!(tag.size > 0)) {
      return FailureReason::BadInput;
    }
    std::vector<Eigen::Vector2d> directions;
    for (const std::optional<Eigen::Vector3d>& direction :
         gompeicv::lens::unproject(view.intrinsics, observation.corners)) {
      if (direction.has_value()) {
        directions.emplace_back(direction->head<2>());
      }
    }
    if (directions.size() == kCornersPerTag) {
      std::ranges::copy(tagCorners(tag.fieldFromTag, tag.size), std::back_inserter(matches.points));
      std::ranges::copy(directions, std::back_inserter(matches.directions));
    }
  }
  if (matches.points.empty()) {
    return FailureReason::NotEnoughMeasurements;
  }
  return matches;
}

Eigen::Isometry3d toIsometry(const cv::Vec3d& rotation, const cv::Vec3d& translation) {
  cv::Matx33d matrix;
  cv::Rodrigues(rotation, matrix);
  Eigen::Isometry3d result = Eigen::Isometry3d::Identity();
  result.linear() = Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(matrix.val);
  result.translation() = Eigen::Map<const Eigen::Vector3d>(translation.val);
  return result;
}

// Every solution, as fieldFromCamera. OpenCV is given the points in the object's frame.
std::vector<Eigen::Isometry3d> solve(const Matches& matches,
                                     const Eigen::Isometry3d& fieldFromObject,
                                     const cv::SolvePnPMethod method) {
  const Eigen::Isometry3d objectFromField = fieldFromObject.inverse();
  std::vector<cv::Point3d> points;
  std::vector<cv::Point2d> pixels;
  for (std::size_t i = 0; i < matches.points.size(); ++i) {
    const Eigen::Vector3d point = objectFromField * matches.points[i];
    points.emplace_back(point.x(), point.y(), point.z());
    pixels.emplace_back(matches.directions[i].x(), matches.directions[i].y());
  }

  // The directions have no lens in them any more, so the camera matrix is the identity.
  std::vector<cv::Vec3d> rotations;
  std::vector<cv::Vec3d> translations;
  cv::solvePnPGeneric(points, pixels, cv::Matx33d::eye(), cv::noArray(), rotations, translations,
                      false, method);

  std::vector<Eigen::Isometry3d> poses;
  poses.reserve(rotations.size());
  for (std::size_t i = 0; i < rotations.size(); ++i) {
    poses.push_back(fieldFromObject * toIsometry(rotations[i], translations[i]).inverse());
  }
  return poses;
}

bool hasPointBehind(const Eigen::Isometry3d& fieldFromCamera,
                    const std::vector<Eigen::Vector3d>& points) {
  const Eigen::Isometry3d cameraFromField = fieldFromCamera.inverse();
  return std::ranges::any_of(
      points, [&](const Eigen::Vector3d& point) { return (cameraFromField * point).z() <= 0; });
}

}  // namespace

std::variant<std::vector<Eigen::Isometry3d>, FailureReason> solveClosedForm(const ClosedForm solver,
                                                                            const CameraView& view,
                                                                            const TagMap& map) {
  const std::variant<Matches, FailureReason> matched = match(view, map);
  if (const auto* failure = std::get_if<FailureReason>(&matched)) {
    return *failure;
  }
  const auto& matches = std::get<Matches>(matched);
  if (solver == ClosedForm::IppeSquare && matches.points.size() > kCornersPerTag) {
    return FailureReason::BadInput;
  }

  // Not the field's frame: far from its origin, SQPnP loses enough precision to return the
  // wrong flip of a single tag, even from perfect corners.
  const PointsFrame frame = frameOf(matches.points);
  if (solver != ClosedForm::Sqpnp && !frame.coplanar) {
    return FailureReason::BadInput;
  }

  std::vector<Eigen::Isometry3d> poses;
  try {
    poses = solver == ClosedForm::Sqpnp
                ? solve(matches, frame.fieldFromPoints, cv::SOLVEPNP_SQPNP)
                : solve(matches,
                        turnedForIppe(frame.fieldFromPoints, matches.points, matches.directions),
                        cv::SOLVEPNP_IPPE);
  } catch (const cv::Exception&) {
    // SQPnP throws if the corners are all in one place.
    return FailureReason::NotEnoughInformation;
  }

  std::erase_if(poses, [](const Eigen::Isometry3d& pose) { return !pose.matrix().allFinite(); });
  if (poses.empty()) {
    return FailureReason::NotEnoughInformation;
  }
  std::erase_if(
      poses, [&](const Eigen::Isometry3d& pose) { return hasPointBehind(pose, matches.points); });
  if (poses.empty()) {
    return FailureReason::BehindCamera;
  }
  return poses;
}

}  // namespace gompeicv::solver
