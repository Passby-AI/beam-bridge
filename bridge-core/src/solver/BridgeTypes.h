// BeamBridge solver data types (solver role: Yao Tianhui, team member 4).
// Pure C++ (no Qt, no FastCAE GUI dependency) so it can be built and tested in a
// console harness before being wired into the FastCAE APPFlow BeamBridge module.
//
// Unit conventions (see docs/solver-design.md sections 2.7 and 4.1):
//   inputs  : interface units (m, GPa, kg/m^3, kN, kN/m, MPa)
//   SolveResult numeric fields: SI (m, rad, N, N.m, Pa, s -> elapsedMs in ms)
//   x right, y up; downward loads positive in input; w up positive; theta CCW
//   positive; sagging M positive; reactions up positive; edge stress tension positive.
#ifndef BRIDGECORE_BRIDGETYPES_H
#define BRIDGECORE_BRIDGETYPES_H

#include <string>
#include <vector>

namespace Bridge
{
    enum class ErrorCode
    {
        Ok = 0,
        E001_ModelIncomplete,   // missing model/material/section/case
        E002_InvalidParameter,  // E, rho, b/h, spans, mesh invalid
        E003_InvalidLoad,       // load position/range/amplitude or combination invalid
        E004_Unconstrained,     // mechanism / rank-deficient stiffness
        E005_SolveFailed,       // decomposition failed / non-finite result
        E006_BadFile,
        E007_StaleResult
    };

    enum class SupportType { Roller, Fixed };

    struct Support
    {
        double x_m = 0.0;
        SupportType type = SupportType::Roller;
    };

    struct PointLoad
    {
        double x_m = 0.0;
        double P_kN = 0.0;      // downward positive (input units)
    };

    struct UDL
    {
        double x1_m = 0.0;
        double x2_m = 0.0;
        double q_kN_per_m = 0.0; // downward positive (input units)
    };

    struct BasicLoadCase
    {
        std::string name;
        std::vector<PointLoad> point;
        std::vector<UDL> udl;
        bool selfWeight = false;
    };

    struct CombineFactor
    {
        std::string caseName;
        double factor = 0.0;
    };

    struct CombineLoadCase
    {
        std::string name;
        std::vector<CombineFactor> factors;
    };

    struct Material
    {
        double E_GPa = 0.0;
        double rho_kg_m3 = 0.0;        // optional unless selfWeight is used
        double allowStress_MPa = 0.0;  // >0 means limit set; <=0 means "no limit"
    };

    enum class SectionType { Rect, Custom };
    struct Section
    {
        SectionType type = SectionType::Rect;
        double b_m = 0.0, h_m = 0.0;   // Rect
        double A_m2 = 0.0, I_m4 = 0.0, c_m = 0.0; // Custom: c = distance to extreme fibre
        double W_m3 = 0.0;             // Rect: b*h^2/6; Custom: I_m4/c_m (cached by helper)
    };

    struct Project
    {
        std::vector<double> spans_m;
        std::vector<Support> supports;
        double n_elem_per_m = 1.0;      // element size target (meshing may add nodes)
        Material material;
        Section section;
        double g_m_s2 = 9.81;
        std::vector<BasicLoadCase> basicCases;
        std::vector<CombineLoadCase> combineCases;
        double allowDeflectionRatio = 0.0; // >0 means limit set: |w| <= L / ratio
        bool hasSection = false;
    };

    struct Reaction
    {
        int node = -1;
        double x_m = 0.0;
        bool isMoment = false;  // false: vertical force (N, up +); true: moment (N.m, CCW +)
        double value = 0.0;
    };

    // One sampled section along the beam (for curve plotting/export).
    struct Sample
    {
        double x_m = 0.0;
        double w_m = 0.0;        // up positive
        double theta = 0.0;      // CCW positive
        double M_Nm = 0.0;       // sagging positive
        double V_N = 0.0;        // left of concentrated force; see VRight
        double VRight_N = 0.0;   // just right of the point (jump at point loads)
        double sigmaBottom_Pa = 0.0;
        double sigmaTop_Pa = 0.0;
    };

    struct Safety
    {
        bool hasStressLimit = false;
        bool hasDeflectionLimit = false;
        bool stressOk = true;
        bool deflectionOk = true;
        bool allOk = true;       // only meaningful when at least one limit is set
    };

    struct SolveResult
    {
        ErrorCode status = ErrorCode::Ok;
        std::string message;
        std::string caseName;
        double L_m = 0.0;
        int nodeCount = 0;
        int elemCount = 0;
        int dofTotal = 0;
        int dofFree = 0;
        std::vector<double> nodeX_m;
        std::vector<double> w_m;       // up positive
        std::vector<double> theta;     // CCW positive
        std::vector<double> M_Nm;      // sagging positive at nodes
        std::vector<double> V_N;       // shear at nodes: left limit at load points
        std::vector<double> sigmaBottom_Pa;
        std::vector<double> sigmaTop_Pa;
        std::vector<Reaction> reactions;
        std::vector<Sample> samples;
        double maxAbsW_m = 0.0;
        double xAtMaxW_m = 0.0;
        double maxAbsM_Nm = 0.0;
        double xAtMaxM_m = 0.0;
        double maxAbsSigma_Pa = 0.0;
        double xAtMaxSigma_m = 0.0;
        double maxAbsV_N = 0.0;
        double xAtMaxV_m = 0.0;
        double elapsedMs = 0.0;
        double balanceResidual = 0.0;
        Safety safety;
        std::vector<std::string> warnings;
    };
}
#endif
