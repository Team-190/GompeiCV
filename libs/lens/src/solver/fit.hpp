#pragma once
#include "damped_step.hpp"

namespace gompeicv::lens {
Solver applyStep(const SolverSolution& solution, const Step& step);

}
