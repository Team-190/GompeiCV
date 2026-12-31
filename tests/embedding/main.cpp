#include <cstdio>
#ifdef USE_LENS
#include "gompeicv/lens/lens.hpp"
#include "gompeicv/lens/version.hpp"
#endif
#ifdef USE_DETECTOR
#include "gompeicv/detector/version.hpp"
#endif
#ifdef USE_SOLVER
#include "gompeicv/solver/closed_form.hpp"
#include "gompeicv/solver/version.hpp"
#endif

int main() {
#ifdef USE_LENS
  std::puts(gompeicv::lens::version().data());
#endif
#ifdef USE_DETECTOR
  std::puts(gompeicv::detector::version().data());
#endif
#ifdef USE_SOLVER
  std::puts(gompeicv::solver::version().data());
#endif
}
