#ifndef BRIDGECORE_BEAMSOLVER_H
#define BRIDGECORE_BEAMSOLVER_H

#include "BridgeTypes.h"

namespace Bridge
{
    // Euler-Bernoulli 2-node beam element (w, theta per node), small linear static analysis.
    // Pure C++ with Eigen 3.4.0 for the linear system; no GUI/OS dependency.
    // Input fields use interface units (m, GPa, kg/m^3, kN, kN/m, MPa);
    // SolveResult numeric fields are SI (m, rad, N, N.m, Pa); elapsedMs in ms.
    class BeamSolver
    {
    public:
        // Solve one basic or combined load case by name.
        // status Ok: numeric fields valid; otherwise they are empty/invalid and message explains.
        SolveResult solve(const Project& project, const std::string& caseName) const;

        // Validation exposed for unit tests / UI pre-check (does not run the solve).
        // Return true when inputs are acceptable; code/message set otherwise.
        static bool validate(const Project& project, const std::string& caseName,
                             ErrorCode& code, std::string& message);
    };
}
#endif
