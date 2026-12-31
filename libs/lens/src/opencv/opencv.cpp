#include "opencv/opencv.hpp"

#include <opencv2/core/eigen.hpp>

namespace gompeicv::lens {

cv::TermCriteria stoppingCriteria() {
  return {cv::TermCriteria::COUNT + cv::TermCriteria::EPS, 100, 1e-12};
}

cv::Matx33d cameraMatrix(const Intrinsics& intrinsics) {
  return {intrinsics.fx, 0, intrinsics.cx, 0, intrinsics.fy, intrinsics.cy, 0, 0, 1};
}

Intrinsics toIntrinsics(const cv::Matx33d& cameraMatrix,
                        const std::variant<OpenCVDistortion, FisheyeDistortion>& distortion) {
  return {.fx = cameraMatrix(0, 0),
          .fy = cameraMatrix(1, 1),
          .cx = cameraMatrix(0, 2),
          .cy = cameraMatrix(1, 2),
          .distortion = distortion};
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

std::vector<cv::Point2f> toPoints2f(std::span<const Eigen::Vector2d> points) {
  std::vector<cv::Point2f> result;
  result.reserve(points.size());
  for (const auto& point : points) {
    result.emplace_back(static_cast<float>(point.x()), static_cast<float>(point.y()));
  }
  return result;
}

std::vector<cv::Point3f> toPoints3f(std::span<const Eigen::Vector3d> points) {
  std::vector<cv::Point3f> result;
  result.reserve(points.size());
  for (const auto& point : points) {
    result.emplace_back(static_cast<float>(point.x()), static_cast<float>(point.y()),
                        static_cast<float>(point.z()));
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

Eigen::Vector3d toVector3d(const cv::Point3d& point) { return {point.x, point.y, point.z}; }

Eigen::MatrixXd toMatrixXd(const cv::Mat& matrix) {
  Eigen::MatrixXd result;
  cv::cv2eigen(matrix, result);
  return result;
}

}  // namespace gompeicv::lens
