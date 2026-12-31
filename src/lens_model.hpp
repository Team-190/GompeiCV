#pragma once

#include "gompeilens/solver.hpp"

namespace gompeilens {

// How many distortion coefficients the fit can change. They're always the first ones, in
// the order the distortion struct declares them.
int coefficientCount(LensModel lensModel);

}  // namespace gompeilens
