#pragma once

#include <Eigen/Core>
#include <opencv2/core.hpp>
#include <span>
#include <vector>

#include "gompeilens/intrinsics.hpp"

// Conversions between our types and OpenCV's. Not in include/, because the public
// headers don't use OpenCV's types.
namespace gompeilens {

cv::Matx33d cameraMatrix(const Intrinsics& intrinsics);
cv::Point3d toPoint3d(const Eigen::Vector3d& point);
std::vector<cv::Point2d> toPoints2d(std::span<const Eigen::Vector2d> points);
std::vector<cv::Point3d> toPoints3d(std::span<const Eigen::Vector3d> points);
cv::Vec3d toVec3d(const Eigen::Vector3d& vector);
Eigen::Vector2d toVector2d(const cv::Point2d& point);
std::vector<Eigen::Vector2d> toVector2d(const std::vector<cv::Point2d>& points);
Eigen::MatrixXd toMatrixXd(const cv::Mat& matrix);

}  // namespace gompeilens
