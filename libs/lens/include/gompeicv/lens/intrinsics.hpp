#pragma once

#include <variant>
#include <vector>

namespace gompeicv::lens {

// OpenCV's distortion coefficients, in OpenCV's order: k3 really does come after
// p2. lens.cpp and the Jacobian's columns depend on this order.
//   k1, k2, k3  radial
//   k4, k5, k6  radial, the rational model's denominator
//   p1, p2      tangential
//   s1 to s4    thin prism
//   tauX, tauY  sensor tilt, in radians
struct OpenCVDistortion {
  static constexpr int kCoefficientCount = 14;
  double k1 = 0.0;
  double k2 = 0.0;
  double p1 = 0.0;
  double p2 = 0.0;
  double k3 = 0.0;
  double k4 = 0.0;
  double k5 = 0.0;
  double k6 = 0.0;
  double s1 = 0.0;
  double s2 = 0.0;
  double s3 = 0.0;
  double s4 = 0.0;
  double tauX = 0.0;
  double tauY = 0.0;
  bool operator==(const OpenCVDistortion& other) const = default;
  [[nodiscard]] std::vector<double> distortionCoefficients() const {
    return {k1, k2, p1, p2, k3, k4, k5, k6, s1, s2, s3, s4, tauX, tauY};
  }
  // The reverse. Missing coefficients are zero.
  [[nodiscard]] static OpenCVDistortion fromCoefficients(std::vector<double> coefficients) {
    coefficients.resize(kCoefficientCount);
    OpenCVDistortion distortion;
    distortion.k1 = coefficients[0];
    distortion.k2 = coefficients[1];
    distortion.p1 = coefficients[2];
    distortion.p2 = coefficients[3];
    distortion.k3 = coefficients[4];
    distortion.k4 = coefficients[5];
    distortion.k5 = coefficients[6];
    distortion.k6 = coefficients[7];
    distortion.s1 = coefficients[8];
    distortion.s2 = coefficients[9];
    distortion.s3 = coefficients[10];
    distortion.s4 = coefficients[11];
    distortion.tauX = coefficients[12];
    distortion.tauY = coefficients[13];
    return distortion;
  }
};

// Fisheye distortion coefficients. They multiply powers of the angle from the lens
// axis, so they aren't interchangeable with OpenCVDistortion's k1 to k4.
struct FisheyeDistortion {
  static constexpr int kCoefficientCount = 4;
  double k1 = 0.0;
  double k2 = 0.0;
  double k3 = 0.0;
  double k4 = 0.0;
  bool operator==(const FisheyeDistortion& other) const = default;
  [[nodiscard]] std::vector<double> distortionCoefficients() const { return {k1, k2, k3, k4}; }
  // The reverse. Missing coefficients are zero.
  [[nodiscard]] static FisheyeDistortion fromCoefficients(std::vector<double> coefficients) {
    coefficients.resize(kCoefficientCount);
    FisheyeDistortion distortion;
    distortion.k1 = coefficients[0];
    distortion.k2 = coefficients[1];
    distortion.k3 = coefficients[2];
    distortion.k4 = coefficients[3];
    return distortion;
  }
};

// Focal lengths and image center, in pixels, and the lens distortion. (0, 0) is
// the center of the top-left pixel.
struct Intrinsics {
  double fx = 0.0;
  double fy = 0.0;
  double cx = 0.0;
  double cy = 0.0;
  std::variant<OpenCVDistortion, FisheyeDistortion> distortion;
  bool operator==(const Intrinsics& other) const = default;
};
}  // namespace gompeicv::lens
