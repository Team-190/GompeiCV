#pragma once

#include <Eigen/Geometry>
#include <array>
#include <optional>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"

// What a solver is given. Units are metres, radians, seconds and pixels. Every 6x6
// covariance is in the order x, y, z, roll, pitch, yaw (docs/RESULTS.md, covariance).
namespace gompeicv::solver {

// A tag seen in one image.
struct TagObservation {
  int id = 0;
  // Top-left, top-right, bottom-right, bottom-left, as you read the tag. (0, 0) is the
  // centre of the top-left pixel. These are as detected, with the lens distortion in them.
  std::array<Eigen::Vector2d, 4> corners{Eigen::Vector2d::Zero(), Eigen::Vector2d::Zero(),
                                         Eigen::Vector2d::Zero(), Eigen::Vector2d::Zero()};
  // The standard deviation of each corner, in x and in y. It has to be set: zero isn't a
  // real noise.
  double cornerNoise = 0.0;
};

// What one camera saw at one moment.
struct CameraView {
  double captureTime = 0.0;
  gompeicv::lens::Intrinsics intrinsics;
  // Where the camera was on the robot at captureTime, so a camera on a turret needs nothing
  // special. The camera's frame is OpenCV's: see wpilibCameraFromOpenCvCamera.
  Eigen::Isometry3d robotFromCamera = Eigen::Isometry3d::Identity();
  // How well the mount is known, if it is: position along the robot's axes, then a small
  // rotation about them.
  std::optional<Eigen::Matrix<double, 6, 6>> robotFromCameraCovariance;
  std::vector<TagObservation> tags;
};

// A number and its standard deviation.
struct Measured {
  double value = 0.0;
  double stdDev = 0.0;
};

// A rough idea of where the robot is.
struct PosePrior {
  Eigen::Isometry3d fieldFromRobot = Eigen::Isometry3d::Identity();
  Eigen::Matrix<double, 6, 6> covariance = Eigen::Matrix<double, 6, 6>::Zero();
};

// What's already known about the robot at the capture time. Leave out what isn't known: never
// use zero or a huge standard deviation for that.
struct RobotPrior {
  // The robot's rotation in WPILib's convention, so positive pitch is nose down.
  std::optional<Measured> heading;
  std::optional<Measured> roll;
  std::optional<Measured> pitch;
  // The robot's origin above the field's.
  std::optional<Measured> height;
  std::optional<PosePrior> pose;
};

// How the robot moved between two times.
struct OdometryStep {
  double startTime = 0.0;
  double endTime = 0.0;
  // Where the robot was at endTime, in its own frame at startTime.
  Eigen::Isometry3d startFromEnd = Eigen::Isometry3d::Identity();
  // The error in startFromEnd, along and about the axes of the robot's frame at startTime.
  Eigen::Matrix<double, 6, 6> covariance = Eigen::Matrix<double, 6, 6>::Zero();
};

}  // namespace gompeicv::solver
