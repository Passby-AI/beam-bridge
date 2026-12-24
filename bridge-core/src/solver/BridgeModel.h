#ifndef BRIDGECORE_BRIDGEMODEL_H
#define BRIDGECORE_BRIDGEMODEL_H

#include "BridgeTypes.h"
#include <vector>

namespace Bridge
{
    struct Mesh
    {
        double L_m = 0.0;
        std::vector<double> xs;     // sorted unique node coordinates, ending at L
        int nodes = 0;
        int elems = 0;
        // per node: constrained vertical w (roller/fixed) and rotation theta (fixed only)
        std::vector<int> supportType; // 0 free, 1 roller (w=0), 2 fixed (w=0,theta=0)
        std::vector<double> fixedW_reaction; // unused placeholder for diagnostics
    };

    // Validate spans/mesh and generate nodes. Nodes include span ends, support x,
    // point-load positions and UDL interval ends (within tolerance 1e-9 * L).
    // nodeSize_m > 0; if spans empty -> E001; invalid values -> E002.
    bool buildMesh(const Project& p, Mesh& out, ErrorCode& code, std::string& message);

    // Locate an existing node near x (returns index or -1). Tolerance fixed 1e-7 m scaled.
    int findNode(const std::vector<double>& xs, double x);
}
#endif
