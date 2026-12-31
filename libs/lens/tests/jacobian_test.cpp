#include <gtest/gtest.h>

#include <Eigen/Core>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "support/value_of.hpp"

namespace gompeicv::lens {
namespace {

using Points = std::vector<Eigen::Vector3d>;

// Everything the Jacobian has a column for.
struct Parameters {
  Intrinsics intrinsics;
  BoardPose pose;
};

// Pointers to each number, in the order lens.hpp gives for the columns. Written out by
// name, so a wrong order in lens.cpp can't also be here.
std::vector<double*> inColumnOrder(Parameters& p) {
  Intrinsics& in = p.intrinsics;
  std::vector<double*> all{&in.fx, &in.fy, &in.cx, &in.cy};
  if (auto* d = std::get_if<OpenCVDistortion>(&in.distortion)) {
    all.insert(all.end(), {&d->k1, &d->k2, &d->p1, &d->p2, &d->k3, &d->k4, &d->k5, &d->k6, &d->s1,
                           &d->s2, &d->s3, &d->s4, &d->tauX, &d->tauY});
  } else {
    auto& f = std::get<FisheyeDistortion>(in.distortion);
    all.insert(all.end(), {&f.k1, &f.k2, &f.k3, &f.k4});
  }
  all.insert(all.end(),
             {&p.pose.rotation.x(), &p.pose.rotation.y(), &p.pose.rotation.z(),
              &p.pose.translation.x(), &p.pose.translation.y(), &p.pose.translation.z()});
  return all;
}

// How the pixels really change with one number: nudge it both ways and project again.
Eigen::VectorXd numericalColumn(Parameters parameters, std::size_t column, const Points& points) {
  constexpr double kNudge = 1e-5;
  double& number = *inColumnOrder(parameters)[column];
  const double original = number;
  number = original + kNudge;
  const auto above = project(parameters.intrinsics, parameters.pose, points);
  number = original - kNudge;
  const auto below = project(parameters.intrinsics, parameters.pose, points);

  Eigen::VectorXd slopes(2 * std::ssize(points));
  for (std::size_t i = 0; i < points.size(); ++i) {
    slopes.segment<2>(2 * static_cast<Eigen::Index>(i)) =
        (valueOf(above[i]) - valueOf(below[i])) / (2 * kNudge);
  }
  return slopes;
}

// Runs for both models.
template <typename Distortion>
class Jacobian : public testing::Test {
 protected:
  // Every coefficient non-zero and different, and a pose that's turned and off center.
  static Parameters parameters() {
    Parameters p;
    p.intrinsics.fx = 800.0;
    p.intrinsics.fy = 820.0;
    p.intrinsics.cx = 640.0;
    p.intrinsics.cy = 400.0;
    if constexpr (std::is_same_v<Distortion, OpenCVDistortion>) {
      p.intrinsics.distortion = OpenCVDistortion{.k1 = 0.11,
                                                 .k2 = -0.07,
                                                 .p1 = 0.013,
                                                 .p2 = -0.017,
                                                 .k3 = 0.023,
                                                 .k4 = 0.05,
                                                 .k5 = -0.031,
                                                 .k6 = 0.019,
                                                 .s1 = 0.007,
                                                 .s2 = -0.009,
                                                 .s3 = 0.012,
                                                 .s4 = 0.015,
                                                 .tauX = 0.03,
                                                 .tauY = -0.04};
    } else {
      p.intrinsics.distortion =
          FisheyeDistortion{.k1 = 0.08, .k2 = -0.03, .k3 = 0.017, .k4 = -0.005};
    }
    p.pose.rotation = {0.3, -0.4, 0.2};
    p.pose.translation = {0.1, -0.15, 1.1};
    return p;
  }

  // A tilted board that covers a good part of the image.
  static Points board() {
    Points points;
    for (const double x : {-0.4, -0.1, 0.2, 0.5}) {
      for (const double y : {-0.3, 0.05, 0.4}) {
        points.emplace_back(x, y, 0.0);
      }
    }
    return points;
  }

  static void expectMatchesNumericalDerivatives(Parameters p, const Points& points) {
    const Eigen::MatrixXd jacobian = projectWithJacobian(p.intrinsics, p.pose, points).jacobian;
    const std::size_t columns = inColumnOrder(p).size();
    ASSERT_EQ(jacobian.rows(), 2 * std::ssize(points));
    ASSERT_EQ(jacobian.cols(), static_cast<Eigen::Index>(columns));

    for (std::size_t column = 0; column < columns; ++column) {
      const Eigen::VectorXd want = numericalColumn(p, column, points);
      const Eigen::VectorXd got = jacobian.col(static_cast<Eigen::Index>(column));
      const double allowed = 1e-6 * std::max(1.0, want.cwiseAbs().maxCoeff());
      EXPECT_LE((got - want).cwiseAbs().maxCoeff(), allowed) << "column " << column;
    }
  }
};
using Models = testing::Types<OpenCVDistortion, FisheyeDistortion>;
TYPED_TEST_SUITE(Jacobian, Models);

TYPED_TEST(Jacobian, EveryColumnMatchesANumericalDerivative) {
  this->expectMatchesNumericalDerivatives(this->parameters(), this->board());
}

// A rotation of zero has no axis, so its derivative is a special case.
TYPED_TEST(Jacobian, MatchesWithoutARotation) {
  Parameters p = this->parameters();
  p.pose.rotation.setZero();
  this->expectMatchesNumericalDerivatives(p, this->board());
}

TYPED_TEST(Jacobian, ThePoseStartsAfterTheIntrinsics) {
  const Parameters p = this->parameters();
  const auto result = projectWithJacobian(p.intrinsics, p.pose, this->board());
  EXPECT_EQ(result.jacobian.cols(), intrinsicCount(p.intrinsics) + 6);
}

TYPED_TEST(Jacobian, PixelsAreTheSameAsProjects) {
  const Parameters p = this->parameters();
  const Points points{{0.1, 0.2, 0.0}, {0.1, 0.1, -9.0}, {-0.3, 0.1, 0.0}};
  EXPECT_EQ(projectWithJacobian(p.intrinsics, p.pose, points).pixels,
            project(p.intrinsics, p.pose, points));
}

TYPED_TEST(Jacobian, PointsWithoutAPixelHaveZeroRows) {
  Parameters p = this->parameters();
  p.pose = BoardPose{};
  const Points mixed{{0.1, 0.1, -2.0}, {0.1, 0.1, 2.0}, {0.1, 0.1, 0.0}, {0.2, 0.1, 2.0}};
  const Points inFront{mixed[1], mixed[3]};

  const Eigen::MatrixXd got = projectWithJacobian(p.intrinsics, p.pose, mixed).jacobian;
  const Eigen::MatrixXd want = projectWithJacobian(p.intrinsics, p.pose, inFront).jacobian;

  ASSERT_EQ(got.rows(), 8);
  EXPECT_TRUE((got.middleRows(0, 2).array() == 0.0).all()) << "behind";
  EXPECT_TRUE(got.middleRows(2, 2).isApprox(want.middleRows(0, 2), 1e-12));
  EXPECT_TRUE((got.middleRows(4, 2).array() == 0.0).all()) << "exactly beside";
  EXPECT_TRUE(got.middleRows(6, 2).isApprox(want.middleRows(2, 2), 1e-12));
}

TYPED_TEST(Jacobian, NoPointsGiveNoRowsButEveryColumn) {
  const Parameters p = this->parameters();
  const auto result = projectWithJacobian(p.intrinsics, p.pose, Points{});
  EXPECT_TRUE(result.pixels.empty());
  EXPECT_EQ(result.jacobian.rows(), 0);
  EXPECT_EQ(result.jacobian.cols(), intrinsicCount(p.intrinsics) + 6);
}

}  // namespace
}  // namespace gompeicv::lens
