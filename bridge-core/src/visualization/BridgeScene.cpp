#include "BridgeScene.h"

#include "BridgeModel.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace BridgeVisualization
{
    namespace
    {
        void addLine(Scene& scene, LineKind kind,
                     double x1, double y1, double x2, double y2,
                     double value = 0.0)
        {
            Line line;
            line.kind = kind;
            line.x1_m = x1;
            line.y1_m = y1;
            line.x2_m = x2;
            line.y2_m = y2;
            line.value = value;
            scene.lines.push_back(line);
        }

        void addArrow(Scene& scene, LineKind kind, double x,
                      double fromY, double toY, double headSize,
                      double value)
        {
            addLine(scene, kind, x, fromY, x, toY, value);

            const double side = headSize * 0.6;
            const double headY = fromY > toY
                ? toY + headSize
                : toY - headSize;
            addLine(scene, kind, x, toY, x - side, headY, value);
            addLine(scene, kind, x, toY, x + side, headY, value);
        }

        std::string formatValue(double value, const char* unit)
        {
            std::ostringstream text;
            text << std::setprecision(6) << value << " " << unit;
            return text.str();
        }
    }

    bool buildScene(const Bridge::Project& project,
                    const std::string& caseName,
                    Scene& output,
                    std::string& error)
    {
        output = Scene();
        error.clear();

        if (caseName.empty())
        {
            error = "a basic load case must be selected";
            return false;
        }

        const Bridge::BasicLoadCase* loadCase = nullptr;
        for (const Bridge::BasicLoadCase& candidate : project.basicCases)
        {
            if (candidate.name == caseName)
            {
                if (loadCase != nullptr)
                {
                    error = "load case name is not unique";
                    return false;
                }
                loadCase = &candidate;
            }
        }
        if (loadCase == nullptr)
        {
            error = "basic load case not found: " + caseName;
            return false;
        }

        Bridge::Mesh mesh;
        Bridge::ErrorCode code = Bridge::ErrorCode::Ok;
        std::string meshError;
        if (!Bridge::buildMesh(project, mesh, code, meshError))
        {
            error = meshError;
            return false;
        }

        for (const Bridge::PointLoad& load : loadCase->point)
        {
            if (!std::isfinite(load.x_m) || !std::isfinite(load.P_kN) ||
                load.x_m < 0.0 || load.x_m > mesh.L_m)
            {
                error = "point load position or value is invalid";
                return false;
            }
        }
        for (const Bridge::UDL& load : loadCase->udl)
        {
            if (!std::isfinite(load.x1_m) || !std::isfinite(load.x2_m) ||
                !std::isfinite(load.q_kN_per_m) ||
                load.x1_m < 0.0 || load.x2_m > mesh.L_m ||
                load.x1_m >= load.x2_m)
            {
                error = "uniform load range or value is invalid";
                return false;
            }
        }

        Scene scene;
        scene.length_m = mesh.L_m;
        scene.nodeX_m = mesh.xs;
        scene.nodeCount = mesh.nodes;
        scene.elementCount = mesh.elems;
        scene.caseName = caseName;

        for (std::size_t i = 1; i < mesh.xs.size(); ++i)
        {
            addLine(scene, LineKind::Beam,
                    mesh.xs[i - 1], 0.0, mesh.xs[i], 0.0);
        }

        const double symbolWidth = std::max(0.035 * mesh.L_m, 0.15);
        const double symbolHeight = std::max(0.05 * mesh.L_m, 0.25);
        for (const Bridge::Support& support : project.supports)
        {
            const double x = support.x_m;
            if (support.type == Bridge::SupportType::Fixed)
            {
                addLine(scene, LineKind::FixedSupport, x, -symbolHeight,
                        x, symbolHeight * 0.2);
                for (int i = 0; i < 4; ++i)
                {
                    const double y = -symbolHeight + symbolHeight * 0.25 * i;
                    addLine(scene, LineKind::FixedSupport,
                            x - symbolWidth, y,
                            x, y - symbolWidth * 0.35);
                }
            }
            else
            {
                addLine(scene, LineKind::RollerSupport, x, 0.0,
                        x - symbolWidth, -symbolHeight);
                addLine(scene, LineKind::RollerSupport, x, 0.0,
                        x + symbolWidth, -symbolHeight);
                addLine(scene, LineKind::RollerSupport,
                        x - symbolWidth, -symbolHeight,
                        x + symbolWidth, -symbolHeight);
            }
        }

        const double arrowHeight = std::max(0.10 * mesh.L_m, 0.5);
        const double arrowHead = std::max(0.012 * mesh.L_m, 0.08);
        for (const Bridge::PointLoad& load : loadCase->point)
        {
            if (load.P_kN == 0.0)
                continue;

            const double fromY = load.P_kN > 0.0 ? arrowHeight : 0.0;
            const double toY = load.P_kN > 0.0 ? 0.0 : arrowHeight;
            addArrow(scene, LineKind::PointLoad, load.x_m, fromY, toY,
                     arrowHead, load.P_kN);

            Label label;
            label.x_m = load.x_m;
            label.y_m = arrowHeight + 0.06 * mesh.L_m;
            label.text = formatValue(load.P_kN, "kN");
            scene.labels.push_back(label);
        }

        for (const Bridge::UDL& load : loadCase->udl)
        {
            if (load.q_kN_per_m == 0.0)
                continue;

            addLine(scene, LineKind::UdlExtent,
                    load.x1_m, arrowHeight, load.x2_m, arrowHeight,
                    load.q_kN_per_m);

            const double interval = load.x2_m - load.x1_m;
            const int divisions = std::max(
                1, std::min(12, static_cast<int>(
                    std::ceil(12.0 * interval / mesh.L_m))));
            for (int i = 0; i <= divisions; ++i)
            {
                const double x = load.x1_m +
                    interval * static_cast<double>(i) / divisions;
                const double fromY = load.q_kN_per_m > 0.0
                    ? arrowHeight : 0.0;
                const double toY = load.q_kN_per_m > 0.0
                    ? 0.0 : arrowHeight;
                addArrow(scene, LineKind::UdlArrow, x, fromY, toY,
                         arrowHead, load.q_kN_per_m);
            }

            Label label;
            label.x_m = (load.x1_m + load.x2_m) * 0.5;
            label.y_m = arrowHeight + 0.06 * mesh.L_m;
            label.text = formatValue(load.q_kN_per_m, "kN/m");
            scene.labels.push_back(label);
        }

        output = scene;
        return true;
    }
}
