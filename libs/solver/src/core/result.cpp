#include "gompeicv/solver/result.hpp"

#include <cmath>
#include <limits>

namespace gompeicv::solver {

StdDevs2d toStdDevs2d(const Candidate& candidate) {
  StdDevs2d stdDevs{.x = std::sqrt(candidate.covariance(0, 0)),
                    .y = std::sqrt(candidate.covariance(1, 1)),
                    .heading = std::numeric_limits<double>::infinity()};

  // Heading is the direction of the robot's x axis on the floor: atan2(forward.y, forward.x).
  const Eigen::Vector3d forward = candidate.fieldFromRobot.linear().col(0);
  const double onFloor = forward.head<2>().squaredNorm();
  if (onFloor > 0) {
    // How it changes with a small rotation about each of the field's axes. On a level robot
    // only the last one counts.
    const Eigen::Vector3d change(-forward.z() * forward.x() / onFloor,
                                 -forward.z() * forward.y() / onFloor, 1.0);
    stdDevs.heading =
        std::sqrt(change.dot(candidate.covariance.bottomRightCorner<3, 3>() * change));
  }
  return stdDevs;
}

}  // namespace gompeicv::solver
