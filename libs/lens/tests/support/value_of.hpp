#pragma once

#include <gtest/gtest.h>

#include <limits>
#include <optional>

namespace gompeicv::lens {

// The vector inside, or a failed test and NaNs if there isn't one.
template <typename Vector>
Vector valueOf(const std::optional<Vector>& vector) {
  if (!vector.has_value()) {
    ADD_FAILURE() << "has no value";
    return Vector::Constant(std::numeric_limits<double>::quiet_NaN());
  }
  return *vector;
}

}  // namespace gompeicv::lens
