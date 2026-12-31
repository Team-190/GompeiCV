#include "gompeilens/lens/lens.hpp"

#include <algorithm>
#include <opencv2/calib3d.hpp>
#include <optional>
#include <span>
#include <variant>
#include <vector>

#include "gompeilens/lens/intrinsics.hpp"
#include "lens/lens_reach.hpp"
#include "opencv/opencv.hpp"

namespace gompeilens {
namespace {

// How far, in pixels, a direction may land from its pixel when projected again.
constexpr double kMaxRoundTripError = 1e-6;

constexpr int kCameraMatrixParameterCount = 4;  // fx, fy, cx, cy
constexpr int kPoseParameterCount = 6;          // rotation, then translation

std::vector<cv::Point2d> projectAll(const OpenCVDistortion& distortion,
                                    const std::vector<cv::Point3d>& points, const BoardPose& pose,
                                    const cv::Matx33d& cameraMatrix,
                                    cv::OutputArray jacobian = cv::noArray()) {
  std::vector<cv::Point2d> projections;
  cv::projectPoints(points, toVec3d(pose.rotation), toVec3d(pose.translation), cameraMatrix,
                    distortion.distortionCoefficients(), projections, jacobian);
  return projections;
}

std::vector<cv::Point2d> projectAll(const FisheyeDistortion& distortion,
                                    const std::vector<cv::Point3d>& points, const BoardPose& pose,
                                    const cv::Matx33d& cameraMatrix,
                                    cv::OutputArray jacobian = cv::noArray()) {
  std::vector<cv::Point2d> projections;
  cv::fisheye::projectPoints(points, projections, toVec3d(pose.rotation), toVec3d(pose.translation),
                             cameraMatrix, distortion.distortionCoefficients(), 0, jacobian);
  return projections;
}

std::vector<cv::Point2d> projectAll(const Intrinsics& intrinsics,
                                    const std::vector<cv::Point3d>& points, const BoardPose& pose,
                                    cv::OutputArray jacobian = cv::noArray()) {
  return std::visit(
      [&](const auto& distortion) {
        return projectAll(distortion, points, pose, cameraMatrix(intrinsics), jacobian);
      },
      intrinsics.distortion);
}

// Puts OpenCV's Jacobian columns in the order lens.hpp gives.
Eigen::MatrixXd reorder(const OpenCVDistortion&, const Eigen::MatrixXd& jacobian) {
  Eigen::MatrixXd result(jacobian.rows(), jacobian.cols());
  result << jacobian.rightCols(kCameraMatrixParameterCount + OpenCVDistortion::kCoefficientCount),
      jacobian.leftCols(kPoseParameterCount);
  return result;
}

Eigen::MatrixXd reorder(const FisheyeDistortion&, const Eigen::MatrixXd& jacobian) {
  // The column left out is the skew.
  return jacobian.leftCols(kCameraMatrixParameterCount + FisheyeDistortion::kCoefficientCount +
                           kPoseParameterCount);
}

std::vector<Eigen::Vector2d> unprojectAll(const OpenCVDistortion& distortion,
                                          const std::vector<cv::Point2d>& pixels,
                                          const cv::Matx33d& cameraMatrix) {
  std::vector<cv::Point2d> unprojections;
  cv::undistortPoints(pixels, unprojections, cameraMatrix, distortion.distortionCoefficients(),
                      cv::noArray(), cv::noArray(), stoppingCriteria());
  return toVector2d(unprojections);
}

std::vector<Eigen::Vector2d> unprojectAll(const FisheyeDistortion& distortion,
                                          const std::vector<cv::Point2d>& pixels,
                                          const cv::Matx33d& cameraMatrix) {
  std::vector<cv::Point2d> unprojections;
  cv::fisheye::undistortPoints(pixels, unprojections, cameraMatrix,
                               distortion.distortionCoefficients(), cv::noArray(), cv::noArray(),
                               stoppingCriteria());
  return toVector2d(unprojections);
}

// The smallest that OpenCVDistortion's denominator may be. Simulated fits below this had
// expected errors far from their true ones (docs/CALIBRATION.md).
constexpr double kMinDenominator = 0.3;
constexpr int kDenominatorSteps = 200;

bool reachesAll(const OpenCVDistortion& distortion,
                const std::span<const std::optional<Eigen::Vector3d>> directions) {
  double maxSquaredRadius = 0.0;
  for (const auto& direction : directions) {
    if (!direction.has_value()) {
      return false;
    }
    maxSquaredRadius = std::max(maxSquaredRadius, direction->head<2>().squaredNorm());
  }
  for (int step = 1; step <= kDenominatorSteps; ++step) {
    const double r2 = maxSquaredRadius * step / kDenominatorSteps;
    const double denominator = 1 + r2 * (distortion.k4 + r2 * (distortion.k5 + r2 * distortion.k6));
    if (denominator < kMinDenominator) {
      return false;
    }
  }
  return true;
}

bool reachesAll(const FisheyeDistortion& /*distortion*/,
                const std::span<const std::optional<Eigen::Vector3d>> /*directions*/) {
  return true;
}

}  // namespace

int intrinsicCount(const Intrinsics& intrinsics) {
  return kCameraMatrixParameterCount +
         std::visit([](const auto& distortion) { return distortion.kCoefficientCount; },
                    intrinsics.distortion);
}

std::vector<std::optional<Eigen::Vector2d>> project(const Intrinsics& intrinsics,
                                                    const BoardPose& pose,
                                                    const std::span<const Eigen::Vector3d> points) {
  if (points.empty()) {
    return {};
  }

  const std::vector<cv::Point3d> opencvPoints = toPoints3d(points);
  const std::vector<cv::Point2d> pixels = projectAll(intrinsics, opencvPoints, pose);

  cv::Matx33d rotationMatrix;
  cv::Rodrigues(toVec3d(pose.rotation), rotationMatrix);

  std::vector<std::optional<Eigen::Vector2d>> projections;

  for (std::size_t i = 0; i < opencvPoints.size(); ++i) {
    const double depth = rotationMatrix(2, 0) * opencvPoints[i].x +
                         rotationMatrix(2, 1) * opencvPoints[i].y +
                         rotationMatrix(2, 2) * opencvPoints[i].z + pose.translation.z();
    if (depth <= 0) {
      projections.emplace_back(std::nullopt);
      continue;
    }
    projections.emplace_back(toVector2d(pixels[i]));
  }

  return projections;
}

ProjectionWithJacobian projectWithJacobian(const Intrinsics& intrinsics, const BoardPose& pose,
                                           std::span<const Eigen::Vector3d> points) {
  ProjectionWithJacobian projection;
  projection.pixels = project(intrinsics, pose, points);
  if (projection.pixels.empty()) {
    projection.jacobian = Eigen::MatrixXd(0, intrinsicCount(intrinsics) + kPoseParameterCount);
    return projection;
  }

  cv::Mat jacobian;
  projectAll(intrinsics, toPoints3d(points), pose, jacobian);
  projection.jacobian =
      std::visit([&](const auto& distortion) { return reorder(distortion, toMatrixXd(jacobian)); },
                 intrinsics.distortion);

  for (std::size_t i = 0; i < projection.pixels.size(); ++i) {
    if (!projection.pixels[i]) {
      projection.jacobian.middleRows(static_cast<Eigen::Index>(2 * i), 2).setZero();
    }
  }

  return projection;
}

std::vector<std::optional<Eigen::Vector3d>> unproject(const Intrinsics& intrinsics,
                                                      std::span<const Eigen::Vector2d> pixels) {
  if (pixels.empty()) {
    return {};
  }

  const std::vector<Eigen::Vector3d> directions = std::visit(
      [&](const auto& distortion) {
        std::vector<Eigen::Vector3d> result;
        const std::vector<Eigen::Vector2d> unprojections =
            unprojectAll(distortion, toPoints2d(pixels), cameraMatrix(intrinsics));
        result.reserve(unprojections.size());
        for (const auto& point : unprojections) {
          result.emplace_back(point.x(), point.y(), 1.0);
        }
        return result;
      },
      intrinsics.distortion);

  const std::vector<cv::Point2d> projected =
      projectAll(intrinsics, toPoints3d(directions), BoardPose{});

  std::vector<std::optional<Eigen::Vector3d>> unprojections;
  for (std::size_t i = 0; i < projected.size(); ++i) {
    if ((toVector2d(projected[i]) - pixels[i]).norm() <= kMaxRoundTripError) {
      unprojections.emplace_back(directions[i]);
    } else {
      unprojections.emplace_back(std::nullopt);
    }
  }

  return unprojections;
}

bool reachesWholePicture(const Intrinsics& intrinsics,
                         const std::span<const std::optional<Eigen::Vector3d>> directions) {
  return std::visit([&](const auto& distortion) { return reachesAll(distortion, directions); },
                    intrinsics.distortion);
}

}  // namespace gompeilens
