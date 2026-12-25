#ifndef BRIDGE_VISUALIZATION_BRIDGESCENE_H
#define BRIDGE_VISUALIZATION_BRIDGESCENE_H

#include "BridgeTypes.h"

#include <string>
#include <vector>

namespace BridgeVisualization
{
    enum class LineKind
    {
        Beam,
        RollerSupport,
        FixedSupport,
        PointLoad,
        UdlExtent,
        UdlArrow
    };

    struct Line
    {
        LineKind kind = LineKind::Beam;
        double x1_m = 0.0;
        double y1_m = 0.0;
        double x2_m = 0.0;
        double y2_m = 0.0;
        double value = 0.0;
    };

    struct Label
    {
        double x_m = 0.0;
        double y_m = 0.0;
        std::string text;
    };

    struct Scene
    {
        double length_m = 0.0;
        int nodeCount = 0;
        int elementCount = 0;
        std::string caseName;
        std::vector<double> nodeX_m;
        std::vector<Line> lines;
        std::vector<Label> labels;
    };

    // Coordinates remain in engineering metres; y is positive upward.
    // A failed rebuild clears output so a caller cannot retain stale graphics.
    bool buildScene(const Bridge::Project& project,
                    const std::string& caseName,
                    Scene& output,
                    std::string& error);
}

#endif
