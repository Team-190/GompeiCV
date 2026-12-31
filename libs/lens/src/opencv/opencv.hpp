#pragma once

#include <Eigen/Core>
#include <opencv2/core.hpp>
#include <span>
#include <variant>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"

// Conversions between our types and OpenCV's. Not in include/, because the public
// headers don't use OpenCV's types.
namespace gompeicv::lens {

// When an iterative OpenCV function stops: after 100 steps, or once a step barely changes
// anything.
cv::TermCriteria stoppingCriteria();

cv::Matx33d cameraMatrix(const Intrinsics& intrinsics);
Intrinsics toIntrinsics(const cv::Matx33d& cameraMatrix,
                        const std::variant<OpenCVDistortion, FisheyeDistortion>& distortion);
cv::Point3d toPoint3d(const Eigen::Vector3d& point);
std::vector<cv::Point2d> toPoints2d(std::span<const Eigen::Vector2d> points);
std::vector<cv::Point3d> toPoints3d(std::span<const Eigen::Vector3d> points);
// In floats, because cv::calibrateCamera doesn't take doubles.
std::vector<cv::Point2f> toPoints2f(std::span<const Eigen::Vector2d> points);
std::vector<cv::Point3f> toPoints3f(std::span<const Eigen::Vector3d> points);
cv::Vec3d toVec3d(const Eigen::Vector3d& vector);
Eigen::Vector2d toVector2d(const cv::Point2d& point);
std::vector<Eigen::Vector2d> toVector2d(const std::vector<cv::Point2d>& points);
Eigen::Vector3d toVector3d(const cv::Point3d& point);
Eigen::MatrixXd toMatrixXd(const cv::Mat& matrix);

}  // namespace gompeicv::lens
