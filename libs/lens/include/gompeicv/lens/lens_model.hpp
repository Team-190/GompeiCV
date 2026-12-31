#pragma once

#include <cstdint>

namespace gompeicv::lens {

// Which distortion coefficients the fit can change. The rest stay at zero.
enum class LensModel : std::uint8_t {
  Radial2,            // k1, k2
  Radial2Tangential,  // k1, k2, p1, p2
  Radial3Tangential,  // k1, k2, p1, p2, k3
  Rational,           // the above, and k4, k5, k6
  RationalThinPrism,  // the above, and s1 to s4
  Full,               // all 14, with tauX and tauY
  Fisheye             // FisheyeDistortion's k1 to k4
};

// How many distortion coefficients the fit can change. They're always the first ones, in
// the order the distortion struct declares them.
int coefficientCount(LensModel lensModel);

}  // namespace gompeicv::lens
