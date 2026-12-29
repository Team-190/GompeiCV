#pragma once

#include <string_view>

namespace gompeilens {

// The GompeiLens version, e.g. "0.1.0". Saved with calibration results, so it's
// known which version made them.
std::string_view version();

}  // namespace gompeilens
