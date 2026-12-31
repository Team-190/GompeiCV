#include <cstdio>
#ifdef USE_LENS
#include "gompeilens/lens/lens.hpp"
#include "gompeilens/version.hpp"
#endif
#ifdef USE_DETECT
#include "gompeidetect/version.hpp"
#endif
#ifdef USE_SOLVE
#include "gompeisolve/closed_form.hpp"
#include "gompeisolve/version.hpp"
#endif

int main() {
#ifdef USE_LENS
  std::puts(gompeilens::version().data());
#endif
#ifdef USE_DETECT
  std::puts(gompeidetect::version().data());
#endif
#ifdef USE_SOLVE
  std::puts(gompeisolve::version().data());
#endif
}
