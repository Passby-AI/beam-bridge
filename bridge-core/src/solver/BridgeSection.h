#ifndef BRIDGECORE_BRIDGESECTION_H
#define BRIDGECORE_BRIDGESECTION_H

#include "BridgeTypes.h"

namespace Bridge
{
    // Fill A_m2, I_m4, c_m, W_m3 for a rectangular (b,h > 0) or custom (A,I,c > 0) section.
    // Returns false when parameters are missing/not finite/non-positive.
    bool computeSectionProperties(const Section& in, Section& out, std::string& errField);

    // Characteristic bending stress from extreme-fibre bending moment magnitude:
    // |sigma| = |M| / W  (W in m^3, M in N.m -> Pa).
    double bendingStress( const Section& sec, double M_Nm );
}
#endif
