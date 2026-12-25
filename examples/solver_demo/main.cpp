#include "BeamSolver.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

int main()
{
    const double span_m = 10.0;
    const double midspan_m = span_m / 2.0;

    Bridge::Project project;
    project.spans_m = {span_m};
    project.n_elem_per_m = 1.0;
    project.material.E_GPa = 30.0;
    project.section.type = Bridge::SectionType::Rect;
    project.section.b_m = 0.3;
    project.section.h_m = 0.6;
    project.hasSection = true;

    // Both supports restrain vertical displacement and leave rotation free.
    // The bending-only model has no axial degree of freedom.
    Bridge::Support left;
    Bridge::Support right;
    right.x_m = span_m;
    project.supports = {left, right};

    Bridge::BasicLoadCase pointCase;
    pointCase.name = "Midspan point load (100 kN)";
    Bridge::PointLoad pointLoad;
    pointLoad.x_m = midspan_m;
    pointLoad.P_kN = 100.0;
    pointCase.point.push_back(pointLoad);

    Bridge::BasicLoadCase uniformCase;
    uniformCase.name = "Full-span uniform load (20 kN/m)";
    Bridge::UDL uniformLoad;
    uniformLoad.x2_m = span_m;
    uniformLoad.q_kN_per_m = 20.0;
    uniformCase.udl.push_back(uniformLoad);
    project.basicCases = {pointCase, uniformCase};

    std::cout << "Simply supported beam | L = 10 m | E = 30 GPa | b x h = 0.3 x 0.6 m\n"
              << "Self-weight off. Deflection and vertical reactions are positive upward.\n"
              << std::fixed << std::setprecision(3);

    const Bridge::BeamSolver solver;
    for (const auto& loadCase : project.basicCases)
    {
        const Bridge::SolveResult result = solver.solve(project, loadCase.name);
        if (result.status != Bridge::ErrorCode::Ok)
        {
            std::cerr << loadCase.name << " failed (code " << static_cast<int>(result.status)
                      << "): " << result.message << '\n';
            return 1;
        }

        // The 1 m mesh places a node at midspan in both cases.
        const auto midspan = std::find(result.nodeX_m.begin(), result.nodeX_m.end(), midspan_m);
        if (midspan == result.nodeX_m.end())
        {
            std::cerr << "Missing midspan node at x = " << midspan_m << " m\n";
            return 1;
        }
        const auto i = midspan - result.nodeX_m.begin();

        // Convert SI results only when displaying them.
        std::cout << '\n' << loadCase.name << '\n'
                  << "  Midspan deflection:    " << result.w_m[i] * 1000.0 << " mm\n"
                  << "  Midspan moment:        " << result.M_Nm[i] / 1000.0 << " kN.m\n"
                  << "  Top bending stress:    " << result.sigmaTop_Pa[i] / 1e6 << " MPa\n"
                  << "  Bottom bending stress: " << result.sigmaBottom_Pa[i] / 1e6 << " MPa\n";
        for (const auto& reaction : result.reactions)
        {
            std::cout << "  Reaction at x = " << reaction.x_m << " m: "
                      << reaction.value / 1000.0 << " kN\n";
        }
    }
}
