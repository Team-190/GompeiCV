#pragma once

#include <string_view>

namespace gompeidetect {

// The GompeiDetect version, e.g. "0.1.0". Saved with benchmark results, so it's known
// which version made them.
std::string_view version();

}  // namespace gompeidetect
