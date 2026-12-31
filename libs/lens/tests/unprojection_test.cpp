#include <gtest/gtest.h>

#include <Eigen/Core>
#include <cstddef>
#include <type_traits>
#include <vector>

#include "gompeicv/lens/intrinsics.hpp"
#include "gompeicv/lens/lens.hpp"
#include "support/value_of.hpp"

namespace gompeicv::lens {
namespace {

using Pixels = std::vector<Eigen::Vector2d>;

// Runs for both models.
template <typename Distortion>
class Unprojection : public testing::Test {
 protected:
  static Intrinsics camera(const Distortion& distortion) {
    return Intrinsics{800.0, 820.0, 640.0, 400.0, distortion};
  }

  // Every coefficient non-zero.
  static Intrinsics distorted() {
    if constexpr (std::is_same_v<Distortion, OpenCVDistortion>) {
      return camera(OpenCVDistortion{.k1 = 0.11,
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
                                     .tauY = -0.04});
    } else {
      return camera(FisheyeDistortion{.k1 = 0.08, .k2 = -0.03, .k3 = 0.017, .k4 = -0.005});
    }
  }

  // Pulls the edges in so far that no direction reaches past about 0.7 focal lengths.
  static Intrinsics strongBarrel() {
    Distortion distortion;
    distortion.k1 = -0.3;
    return camera(distortion);
  }
};
using Models = testing::Types<OpenCVDistortion, FisheyeDistortion>;
TYPED_TEST_SUITE(Unprojection, Models);

TYPED_TEST(Unprojection, UndoesProject) {
  const Intrinsics intrinsics = this->distorted();
  std::vector<Eigen::Vector3d> directions;
  for (const double x : {-0.7, -0.3, 0.0, 0.4, 0.7}) {
    for (const double y : {-0.45, 0.0, 0.2, 0.45}) {
      directions.emplace_back(x, y, 1.0);
    }
  }
  Pixels pixels;
  for (const auto& pixel : project(intrinsics, BoardPose{}, directions)) {
    pixels.push_back(valueOf(pixel));
  }

  const auto got = unproject(intrinsics, pixels);

  ASSERT_EQ(got.size(), directions.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    EXPECT_LE((valueOf(got[i]) - directions[i]).norm(), 1e-8) << "direction " << i;
  }
}

TYPED_TEST(Unprojection, TheImageCenterLooksStraightAhead) {
  const auto got = unproject(this->strongBarrel(), Pixels{{640.0, 400.0}});
  ASSERT_EQ(got.size(), 1U);
  EXPECT_LE((valueOf(got[0]) - Eigen::Vector3d(0.0, 0.0, 1.0)).norm(), 1e-12);
}

// The good pixels around it must keep their places.
TYPED_TEST(Unprojection, APixelNoDirectionReachesGivesNothing) {
  const auto got =
      unproject(this->strongBarrel(), Pixels{{640.0, 400.0}, {1440.0, 400.0}, {700.0, 400.0}});
  ASSERT_EQ(got.size(), 3U);
  EXPECT_TRUE(got[0].has_value());
  EXPECT_FALSE(got[1].has_value());
  EXPECT_TRUE(got[2].has_value());
}

TYPED_TEST(Unprojection, NoPixelsGiveNoDirections) {
  EXPECT_TRUE(unproject(this->distorted(), Pixels{}).empty());
}

}  // namespace
}  // namespace gompeicv::lens
