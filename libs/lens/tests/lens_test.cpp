#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <new>
#include <variant>

#include "gompeicv/lens/intrinsics.hpp"

namespace gompeicv::lens {
namespace {

// A T made the way `T t;` makes one, in memory that starts out non-zero. A field
// with no default keeps the junk, where a plain local might happen to be zero.
template <typename T>
T defaultInitialized() {
  alignas(T) std::array<std::byte, sizeof(T)> storage{};
  std::ranges::fill(storage, std::byte{0x41});
  return *new (storage.data()) T;
}

TEST(Intrinsics, DefaultsToZerosAndTheOpenCvModel) {
  const auto intrinsics = defaultInitialized<Intrinsics>();
  EXPECT_EQ(intrinsics.fx, 0.0);
  EXPECT_EQ(intrinsics.fy, 0.0);
  EXPECT_EQ(intrinsics.cx, 0.0);
  EXPECT_EQ(intrinsics.cy, 0.0);
  EXPECT_TRUE(std::holds_alternative<OpenCVDistortion>(intrinsics.distortion));
}

TEST(Intrinsics, DistortionDefaultsToZeros) {
  const auto opencv = defaultInitialized<OpenCVDistortion>();
  for (const double coefficient :
       {opencv.k1, opencv.k2, opencv.p1, opencv.p2, opencv.k3, opencv.k4, opencv.k5, opencv.k6,
        opencv.s1, opencv.s2, opencv.s3, opencv.s4, opencv.tauX, opencv.tauY}) {
    EXPECT_EQ(coefficient, 0.0);
  }

  const auto fisheye = defaultInitialized<FisheyeDistortion>();
  for (const double coefficient : {fisheye.k1, fisheye.k2, fisheye.k3, fisheye.k4}) {
    EXPECT_EQ(coefficient, 0.0);
  }
}

TEST(Intrinsics, EachModelHasTheRightNumberOfCoefficients) {
  EXPECT_EQ(OpenCVDistortion::kCoefficientCount, 14);
  EXPECT_EQ(sizeof(OpenCVDistortion), 14 * sizeof(double));
  EXPECT_EQ(FisheyeDistortion::kCoefficientCount, 4);
  EXPECT_EQ(sizeof(FisheyeDistortion), 4 * sizeof(double));
}

TEST(Intrinsics, DifferentModelsAreNotEqual) {
  Intrinsics opencv{};
  opencv.distortion = OpenCVDistortion{};
  Intrinsics fisheye{};
  fisheye.distortion = FisheyeDistortion{};

  EXPECT_TRUE(opencv == opencv);
  EXPECT_FALSE(opencv == fisheye);
}

TEST(Intrinsics, FisheyeCoefficientsAreCompared) {
  Intrinsics a{};
  a.distortion = FisheyeDistortion{};
  Intrinsics b = a;
  EXPECT_TRUE(a == b);

  std::get<FisheyeDistortion>(b.distortion).k4 = 0.1;
  EXPECT_FALSE(a == b);
}

}  // namespace
}  // namespace gompeicv::lens
