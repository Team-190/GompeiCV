#include "gompeicv/solver/result.hpp"

#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <cmath>
#include <numbers>

namespace gompeicv::solver {
namespace {

constexpr double kPi = std::numbers::pi;

Eigen::Matrix3d rotation(const double yaw, const double pitch) {
  return (Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ()) *
          Eigen::AngleAxisd(pitch, Eigen::Vector3d::UnitY()))
      .toRotationMatrix();
}

double heading(const Eigen::Matrix3d& fieldFromRobot) {
  return std::atan2(fieldFromRobot(1, 0), fieldFromRobot(0, 0));
}

TEST(StdDevs2d, AreTheDiagonalForALevelRobot) {
  Candidate candidate;
  candidate.fieldFromRobot.linear() = rotation(2.0, 0.0);
  candidate.covariance.diagonal() << 0.04, 0.09, 100.0, 100.0, 100.0, 0.0025;

  const StdDevs2d stdDevs = toStdDevs2d(candidate);

  EXPECT_NEAR(stdDevs.x, 0.2, 1e-12);
  EXPECT_NEAR(stdDevs.y, 0.3, 1e-12);
  EXPECT_NEAR(stdDevs.heading, 0.05, 1e-12);
}

TEST(StdDevs2d, FollowTheHeadingOfATippedRobot) {
  // One rotation at a time, against how far the heading really turns.
  constexpr double kStep = 1e-6;
  Candidate candidate;
  candidate.fieldFromRobot.linear() = rotation(0.7, -0.5);
  for (int axis = 0; axis < 3; ++axis) {
    SCOPED_TRACE(axis);
    const Eigen::Matrix3d turned =
        Eigen::AngleAxisd(kStep, Eigen::Vector3d::Unit(axis)).toRotationMatrix() *
        candidate.fieldFromRobot.linear();
    const double change = (heading(turned) - 0.7) / kStep;
    candidate.covariance.setZero();
    candidate.covariance(3 + axis, 3 + axis) = 1.0;

    EXPECT_NEAR(toStdDevs2d(candidate).heading, std::abs(change), 1e-5);
  }
}

TEST(StdDevs2d, CountErrorsThatHappenTogether) {
  // Facing 0 degrees and pitched so that heading = yaw - roll. If the two errors are always
  // equal they cancel, and if they're opposite they add up.
  Candidate candidate;
  candidate.fieldFromRobot.linear() = rotation(0.0, -kPi / 4);
  candidate.covariance(3, 3) = 0.01;
  candidate.covariance(5, 5) = 0.01;

  candidate.covariance(3, 5) = candidate.covariance(5, 3) = -0.01;
  EXPECT_NEAR(toStdDevs2d(candidate).heading, 0.2, 1e-9);

  // Not quite 0.01, so that rounding can't take it below zero.
  candidate.covariance(3, 5) = candidate.covariance(5, 3) = 0.0098;
  EXPECT_NEAR(toStdDevs2d(candidate).heading, 0.02, 1e-9);
}

TEST(StdDevs2d, HaveNoHeadingForARobotPointingStraightUp) {
  Candidate candidate;
  // Its x axis is exactly the field's z.
  candidate.fieldFromRobot.linear() << 0, 0, -1,  //
      0, 1, 0,                                    //
      1, 0, 0;
  EXPECT_TRUE(std::isinf(toStdDevs2d(candidate).heading));
}

TEST(Candidate, IsNotTrustedUntilASolverSaysSo) {
  const Candidate candidate;
  EXPECT_FALSE(candidate.covarianceTrusted);
  EXPECT_FALSE(candidate.converged);
}

}  // namespace
}  // namespace gompeicv::solver
