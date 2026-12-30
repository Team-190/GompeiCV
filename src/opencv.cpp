#include "opencv.hpp"

#include <opencv2/core/eigen.hpp>

namespace gompeilens {

cv::Matx33d cameraMatrix(const Intrinsics& intrinsics) {
  return {intrinsics.fx, 0, intrinsics.cx, 0, intrinsics.fy, intrinsics.cy, 0, 0, 1};
}

cv::Point3d toPoint3d(const Eigen::Vector3d& point) { return {point.x(), point.y(), point.z()}; }

std::vector<cv::Point2d> toPoints2d(std::span<const Eigen::Vector2d> points) {
  std::vector<cv::Point2d> result;
  result.reserve(points.size());
  for (const auto& point : points) {
    result.emplace_back(point.x(), point.y());
  }
  return result;
}

std::vector<cv::Point3d> toPoints3d(std::span<const Eigen::Vector3d> points) {
  std::vector<cv::Point3d> result;
  result.reserve(points.size());
  for (const auto& point : points) {
    result.push_back(toPoint3d(point));
  }
  return result;
}

cv::Vec3d toVec3d(const Eigen::Vector3d& vector) { return {vector.x(), vector.y(), vector.z()}; }

Eigen::Vector2d toVector2d(const cv::Point2d& point) { return {point.x, point.y}; }

std::vector<Eigen::Vector2d> toVector2d(const std::vector<cv::Point2d>& points) {
  std::vector<Eigen::Vector2d> result;
  result.reserve(points.size());
  for (const auto& point : points) {
    result.emplace_back(toVector2d(point));
  }
  return result;
}

Eigen::MatrixXd toMatrixXd(const cv::Mat& matrix) {
  Eigen::MatrixXd result;
  cv::cv2eigen(matrix, result);
  return result;
}

}  // namespace gompeilens
