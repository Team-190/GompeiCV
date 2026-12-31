#include "gompeicv/lens/lens_model.hpp"

namespace gompeicv::lens {

int coefficientCount(LensModel lensModel) {
  switch (lensModel) {
    case LensModel::Radial2:
      return 2;
    case LensModel::Radial2Tangential:
      return 4;
    case LensModel::Radial3Tangential:
      return 5;
    case LensModel::Rational:
      return 8;
    case LensModel::RationalThinPrism:
      return 12;
    case LensModel::Full:
      return 14;
    case LensModel::Fisheye:
      return 4;
  }
  return 0;  // LCOV_EXCL_LINE: the switch has every lens model
}

}  // namespace gompeicv::lens
