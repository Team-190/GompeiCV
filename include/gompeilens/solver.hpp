#pragma once
#include <Eigen/Core>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

#include "gompeilens/intrinsics.hpp"
#include "gompeilens/lens.hpp"

namespace gompeilens {

// The board corners found in one picture. points[i] was seen at pixels[i]. Points are
// in the board's frame, in metres.
struct BoardView {
  std::vector<Eigen::Vector3d> points;
  std::vector<Eigen::Vector2d> pixels;
};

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

// width and height are the pictures' size, in pixels. Every picture has the same size.
//
// initialGuess is where the fit starts. Without one, the solver finds its own. Its
// distortion has to be the type lensModel uses, or the result is InvalidInput.
struct SolverInput {
  std::vector<BoardView> views;
  int width = 0;
  int height = 0;
  LensModel lensModel = LensModel::Radial2;
  std::optional<Intrinsics> initialGuess;
};

// poses[i] is where the board was in views[i].
struct SolverSolution {
  Intrinsics intrinsics;
  std::vector<BoardPose> poses;
};

enum class SolverError : std::uint8_t {
  InvalidInput,     // can't be used: points and pixels don't match, fewer than 4 corners in a
                    // picture, no picture size, or a guess of the wrong type
  TooFewViews,      // fewer than 2 pictures
  DegenerateViews,  // enough pictures, but too alike to fit from, such as all face-on
  DidNotConverge    // the fit didn't settle on an answer
};

// Finds the intrinsics, and one board pose per picture, that put the projected points
// closest to the pixels. It has only what every solver can do. Errors, covariance and
// EME are worked out from the solution, by the same code for all of them.
class Solver {
 public:
  virtual ~Solver() = default;
  [[nodiscard]] virtual std::variant<SolverSolution, SolverError> solve(
      const SolverInput& input) const = 0;
};

}  // namespace gompeilens
