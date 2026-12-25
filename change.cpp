#ifndef BRIDGE_SCENE_GEOMETRY_H
#define BRIDGE_SCENE_GEOMETRY_H

#include "BridgeTypes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace BridgeVisualization
{
    struct Segment
    {
        double x1;
        double y1;
        double x2;
        double y2;
    };

    struct Scene
    {
        double lengthM = 0.0;
        std::vector<Segment> segments;
    };

    inline void addLine(Scene& scene,
                        double x1, double y1,
                        double x2, double y2)
    {
        scene.segments.push_back(Segment{x1, y1, x2, y2});
    }

    inline void addVerticalArrow(Scene& scene,
                                 double x, double fromY, double toY,
                                 double headSize)
    {
        addLine(scene, x, fromY, x, toY);

        const double side = headSize * 0.6;
        const double headY = (fromY > toY)
            ? toY + headSize
            : toY - headSize;

        addLine(scene, x, toY, x - side, headY);
        addLine(scene, x, toY, x + side, headY);
    }

    inline bool fail(std::string& error, const char* message)
    {
        error = message;
        return false;
    }

    // caseName 为空时只生成梁和支座；否则额外生成指定基本工况的荷载符号。
    inline bool buildBeamScene(const Bridge::Project& project,
                               const std::string& caseName,
                               Scene& output,
                               std::string& error)
    {
        error.clear();

        Scene scene;
        for (double span : project.spans_m)
        {
            if (!std::isfinite(span) || span <= 0.0)
                return fail(error, "跨径必须是有限正数");

            scene.lengthM += span;
        }

        if (!std::isfinite(scene.lengthM) || scene.lengthM <= 0.0)
            return fail(error, "工程没有有效跨径");

        const double L = scene.lengthM;
        double x = 0.0;
        for (double span : project.spans_m)
        {
            addLine(scene, x, 0.0, x + span, 0.0);
            x += span;
        }

        for (const Bridge::Support& support : project.supports)
        {
            if (!std::isfinite(support.x_m) ||
                support.x_m < 0.0 || support.x_m > L)
                return fail(error, "支座位置超出梁轴范围");
        }

        const Bridge::BasicLoadCase* loadCase = nullptr;
        if (!caseName.empty())
        {
            for (const Bridge::BasicLoadCase& candidate : project.basicCases)
            {
                if (candidate.name == caseName)
                {
                    if (loadCase != nullptr)
                        return fail(error, "工况名称不唯一");
                    loadCase = &candidate;
                }
            }

            if (loadCase == nullptr)
                return fail(error, "找不到指定的基本荷载工况");

            for (const Bridge::PointLoad& load : loadCase->point)
            {
                if (!std::isfinite(load.x_m) ||
                    !std::isfinite(load.P_kN) ||
                    load.x_m < 0.0 || load.x_m > L)
                    return fail(error, "集中荷载位置或数值无效");
            }

            for (const Bridge::UDL& load : loadCase->udl)
            {
                if (!std::isfinite(load.x1_m) ||
                    !std::isfinite(load.x2_m) ||
                    !std::isfinite(load.q_kN_per_m) ||
                    load.x1_m < 0.0 ||
                    load.x2_m > L ||
                    load.x1_m >= load.x2_m)
                    return fail(error, "均布荷载范围或数值无效");
            }
        }

        const double symbolWidth = std::max(0.035 * L, 0.15);
        const double symbolHeight = std::max(0.05 * L, 0.25);

        for (const Bridge::Support& support : project.supports)
        {
            const double sx = support.x_m;

            if (support.type == Bridge::SupportType::Fixed)
            {
                addLine(scene, sx, -symbolHeight, sx, symbolHeight * 0.2);
                for (int i = 0; i < 4; ++i)
                {
                    const double hy = -symbolHeight +
                        symbolHeight * 0.25 * i;
                    addLine(scene, sx - symbolWidth, hy,
                            sx, hy - symbolWidth * 0.35);
                }
            }
            else
            {
                addLine(scene, sx, 0.0,
                        sx - symbolWidth, -symbolHeight);
                addLine(scene, sx, 0.0,
                        sx + symbolWidth, -symbolHeight);
                addLine(scene, sx - symbolWidth, -symbolHeight,
                        sx + symbolWidth, -symbolHeight);
            }
        }

        if (loadCase != nullptr)
        {
            const double arrowHeight = std::max(0.10 * L, 0.5);
            const double arrowHead = std::max(0.012 * L, 0.08);

            for (const Bridge::PointLoad& load : loadCase->point)
            {
                if (load.P_kN == 0.0)
                    continue;

                const double startY = load.P_kN > 0.0 ? arrowHeight : 0.0;
                const double endY = load.P_kN > 0.0 ? 0.0 : arrowHeight;
                addVerticalArrow(scene, load.x_m, startY, endY, arrowHead);
            }

            for (const Bridge::UDL& load : loadCase->udl)
            {
                if (load.q_kN_per_m == 0.0)
                    continue;

                addLine(scene, load.x1_m, arrowHeight,
                        load.x2_m, arrowHeight);

                const double interval = load.x2_m - load.x1_m;
                const int divisions = std::max(
                    1, std::min(12, static_cast<int>(std::ceil(12.0 * interval / L))));

                for (int i = 0; i <= divisions; ++i)
                {
                    const double arrowX = load.x1_m +
                        interval * static_cast<double>(i) / divisions;
                    const double startY = load.q_kN_per_m > 0.0
                        ? arrowHeight : 0.0;
                    const double endY = load.q_kN_per_m > 0.0
                        ? 0.0 : arrowHeight;

                    addVerticalArrow(scene, arrowX,
                                     startY, endY, arrowHead);
                }
            }
        }

        output = scene;
        return true;
    }
}

#endif