#pragma once

#include <Eigen/Geometry>
#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

// What a tag solver returns (docs/RESULTS.md). Units are metres, radians and pixels.
namespace gompeicv::solver {

// The solvers that need no starting guess (docs/SOLVERS.md).
enum class ClosedForm : std::uint8_t {
  IppeSquare,  // exactly one tag. Gives both poses it could have
  Ippe,        // any number of tags on one plane. Gives both poses too
  Sqpnp        // any number of tags anywhere. Usually gives one pose, so with one tag it can
               // be the wrong flip
};

// How one tag fits a candidate pose.
struct TagFit {
  int id = 0;
  // Where each corner was seen, minus where the pose puts it. In the observation's order.
  std::array<Eigen::Vector2d, 4> residuals{Eigen::Vector2d::Zero(), Eigen::Vector2d::Zero(),
                                           Eigen::Vector2d::Zero(), Eigen::Vector2d::Zero()};
  double rmsPixels = 0.0;
  // What the robust loss left of the tag's say, averaged over its corners: 1 is all of it.
  double weight = 1.0;
  // From the lens to the middle of the tag.
  double distance = 0.0;
  // Between the tag's face and the line to the lens: 0 is head-on.
  double viewAngle = 0.0;
  // The average length of its sides in the image.
  double sizePixels = 0.0;
};

// A direction the measurements barely fix.
struct WeakDirection {
  // Unit length, in the covariance's order, so it mixes metres and radians.
  Eigen::Matrix<double, 6, 1> direction = Eigen::Matrix<double, 6, 1>::Zero();
  double stdDev = 0.0;
};

// One pose that could explain the corners.
struct Candidate {
  Eigen::Isometry3d fieldFromRobot = Eigen::Isometry3d::Identity();
  // The camera's frame is OpenCV's.
  Eigen::Isometry3d fieldFromCamera = Eigen::Isometry3d::Identity();
  // How uncertain fieldFromRobot is. The order is x, y, z, roll, pitch, yaw: position along
  // the field's axes, then a small rotation about them. It only covers this candidate's own
  // neighbourhood, not the chance that another candidate is the right one.
  Eigen::Matrix<double, 6, 6> covariance = Eigen::Matrix<double, 6, 6>::Zero();
  // False if the error isn't shaped the way a covariance assumes, as with one tag that's far
  // away or head-on. The real error can then be many times larger.
  bool covarianceTrusted = false;
  // What was minimised: squared errors in standard deviations, after the robust loss.
  double cost = 0.0;
  double rmsPixels = 0.0;
  // The tags that were used.
  std::vector<TagFit> tags;
  std::vector<WeakDirection> weakDirections;
  // What found the starting pose, before refinement.
  ClosedForm start = ClosedForm::Sqpnp;
  int iterations = 0;
  bool converged = false;
};

enum class RejectionReason : std::uint8_t {
  NotInMap,
  BadCorner,     // NaN or infinite
  BehindCamera,  // the pose puts it behind the lens
  Outlier,       // disagrees with the other tags
  FailedCheck    // broke one of the caller's limits
};

// A tag that wasn't used, and why.
struct Rejection {
  int id = 0;
  RejectionReason reason = RejectionReason::NotInMap;
};

struct SolveResult {
  // Best first, and never empty. More than one means the pose can flip.
  std::vector<Candidate> candidates;
  // The first candidate's rmsPixels divided by the second's: near 0 is clear, near 1 is a
  // coin flip. Nothing if there's one candidate.
  std::optional<double> ambiguity;
  std::vector<Rejection> rejections;
  // Whether every point used was on one plane, so a flip was possible.
  bool coplanar = false;
  std::chrono::nanoseconds duration{0};
};

enum class FailureReason : std::uint8_t {
  NotEnoughMeasurements,  // no known tags in view
  NotEnoughInformation,   // the measurements leave a direction free
  DidNotConverge,         // ran out of iterations, or the step blew up
  BehindCamera,           // every solution puts tags behind the lens
  BadInput                // such as a tag with no size, or corners with no noise
};

// Why there's no pose.
struct SolveFailure {
  FailureReason reason = FailureReason::BadInput;
  std::vector<Rejection> rejections;
};

// What WPILib's pose estimator takes.
struct StdDevs2d {
  double x = 0.0;
  double y = 0.0;
  double heading = 0.0;
};

// The candidate's standard deviations on the floor. Heading is worked out from all three
// rotations, so it's right for a tipped robot too. It's infinite for a robot pointing
// straight up or down, which has no heading.
StdDevs2d toStdDevs2d(const Candidate& candidate);

}  // namespace gompeicv::solver
