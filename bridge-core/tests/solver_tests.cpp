// console self-tests for Bridge::BeamSolver (no external test framework).
// Build/run: see bridge-core/README.md (MSVC + qmake/jom or the provided build script).
// Reference values: docs/solver-design.md 4.2 (closed-form Euler-Bernoulli solutions).
#include "../src/solver/BeamSolver.h"
#include "../src/solver/BridgeSection.h"
#include "../src/visualization/BridgeScene.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace Bridge;

static int g_fail = 0, g_pass = 0;
static void check(bool cond, const std::string& name, const std::string& detail = "")
{
    if (cond) { ++g_pass; std::printf("[PASS] %s\n", name.c_str()); }
    else { ++g_fail; std::printf("[FAIL] %s %s\n", name.c_str(), detail.c_str()); }
}
static void checkNear(double got, double exp, double relTol, const std::string& name,
                      const std::string& unit = "", double absFloor = 0.0)
{
    const double err = std::fabs(got - exp) / (std::fabs(exp) > absFloor ? std::fabs(exp) : 1.0);
    const bool ok = err <= relTol || std::fabs(got - exp) <= absFloor;
    if (ok) ++g_pass; else ++g_fail;
    std::printf("[%s] %-46s got=%.9g exp=%.9g relErr=%.3e%s\n", ok ? "PASS" : "FAIL", name.c_str(), got, exp, err, unit.c_str());
}
static Project baseProject()
{
    Project p;
    p.material.E_GPa = 30.0; p.material.rho_kg_m3 = 2500.0; p.material.allowStress_MPa = 0.0;
    p.section = Section(); p.section.type = SectionType::Rect; p.section.b_m = 0.3; p.section.h_m = 0.6; p.hasSection = true;
    p.n_elem_per_m = 1.0; p.g_m_s2 = 9.81; p.allowDeflectionRatio = 0.0;
    return p;
}
static int nodeAt(const SolveResult& r, double x)
{
    int best = -1; double bd = 1e9;
    for (size_t i = 0; i < r.nodeX_m.size(); ++i) { double d = std::fabs(r.nodeX_m[i] - x); if (d < bd) { bd = d; best = int(i); } }
    return (bd < 1e-6) ? best : -1;
}
static double sumReactions(const SolveResult& r, bool moment = false)
{
    double s = 0; for (const auto& x : r.reactions) if (x.isMoment == moment) s += x.value; return s;
}

static int countLines(const BridgeVisualization::Scene& scene,
                      BridgeVisualization::LineKind kind)
{
    int count = 0;
    for (const auto& line : scene.lines)
        if (line.kind == kind) ++count;
    return count;
}

static bool hasNodeAt(const BridgeVisualization::Scene& scene, double x)
{
    for (double nodeX : scene.nodeX_m)
        if (std::fabs(nodeX - x) < 1e-12) return true;
    return false;
}

static bool hasDownwardShaft(const BridgeVisualization::Scene& scene,
                             BridgeVisualization::LineKind kind)
{
    for (const auto& line : scene.lines)
        if (line.kind == kind && std::fabs(line.x1_m - line.x2_m) < 1e-12 &&
            line.y1_m > line.y2_m)
            return true;
    return false;
}

static void checkVisualizationScene()
{
    using namespace BridgeVisualization;

    Project project = baseProject();
    project.spans_m = {10.0};
    project.supports = {{0.0, SupportType::Roller},
                        {10.0, SupportType::Roller}};
    BasicLoadCase q;
    q.name = "Q";
    q.udl = {{0.0, 10.0, 20.0}};
    BasicLoadCase p;
    p.name = "P";
    p.point = {{5.0, 100.0}};
    project.basicCases = {q, p};

    Scene scene;
    std::string error;
    check(buildScene(project, "Q", scene, error), "visualization Q scene builds", error);
    check(scene.nodeCount == 11 && scene.elementCount == 10 &&
          scene.nodeX_m.size() == 11,
          "visualization uses mesh nodes and elements");
    check(countLines(scene, LineKind::Beam) == 10,
          "visualization connects adjacent mesh nodes");
    check(countLines(scene, LineKind::RollerSupport) == 6,
          "visualization draws both roller supports");
    check(countLines(scene, LineKind::UdlExtent) == 1 &&
          countLines(scene, LineKind::UdlArrow) > 0,
          "visualization Q shows full-span distributed load");
    check(hasDownwardShaft(scene, LineKind::UdlArrow),
          "positive Q arrows point downward");
    check(!scene.labels.empty() && scene.labels[0].text == "20 kN/m",
          "visualization Q labels load value and unit");

    check(buildScene(project, "P", scene, error), "visualization P scene builds", error);
    check(scene.caseName == "P" &&
          countLines(scene, LineKind::UdlExtent) == 0 &&
          countLines(scene, LineKind::UdlArrow) == 0 &&
          countLines(scene, LineKind::PointLoad) == 3,
          "switching Q to P replaces old load graphics");
    check(scene.labels.size() == 1 && scene.labels[0].text == "100 kN" &&
          std::fabs(scene.labels[0].x_m - 5.0) < 1e-12,
          "visualization P labels centered point load");
    check(hasDownwardShaft(scene, LineKind::PointLoad),
          "positive P arrow points downward");

    project.spans_m = {12.0};
    project.supports = {{0.0, SupportType::Roller},
                        {12.0, SupportType::Roller}};
    project.basicCases[0].udl = {{0.0, 12.0, 20.0}};
    project.basicCases[1].point = {{6.0, 100.0}};
    check(buildScene(project, "P", scene, error) &&
          scene.length_m == 12.0 && scene.elementCount == 12 &&
          std::fabs(scene.nodeX_m.back() - 12.0) < 1e-12 &&
          std::fabs(scene.labels[0].x_m - 6.0) < 1e-12,
          "visualization follows updated 12 m project geometry");
    check(buildScene(project, "Q", scene, error) &&
          scene.length_m == 12.0 &&
          countLines(scene, LineKind::UdlExtent) == 1 &&
          std::fabs(scene.labels[0].x_m - 6.0) < 1e-12,
          "visualization Q follows updated 12 m load range");

    project.supports.push_back({3.25, SupportType::Roller});
    project.basicCases[0].udl = {{1.25, 11.5, 20.0}};
    check(buildScene(project, "Q", scene, error) &&
          scene.nodeCount == 16 && scene.elementCount == 15 &&
          hasNodeAt(scene, 1.25) && hasNodeAt(scene, 3.25) &&
          hasNodeAt(scene, 11.5),
          "visualization preserves support and load mesh nodes");

    check(!buildScene(project, "missing", scene, error) &&
          !error.empty() && scene.lines.empty() && scene.labels.empty(),
          "missing case reports error and clears stale graphics");

    bool stable = true;
    for (int i = 0; i < 4; ++i)
    {
        stable = stable && buildScene(project, "Q", scene, error) &&
                 countLines(scene, LineKind::PointLoad) == 0;
        stable = stable && buildScene(project, "P", scene, error) &&
                 countLines(scene, LineKind::UdlArrow) == 0;
    }
    check(stable, "repeated Q/P refreshes do not accumulate load graphics");
}

int main()
{
    BeamSolver sol;
    checkVisualizationScene();

    // ---------------- V-001: simply supported, L=10 m, full UDL 20 kN/m, 10 elems ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.n_elem_per_m = 1.0;
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase q; q.name = "Q"; q.udl = {{0.0, 10.0, 20.0}}; p.basicCases = {q};
        SolveResult r = sol.solve(p, "Q");
        check(r.status == ErrorCode::Ok, "V-001 solve status", r.message);
        int im = nodeAt(r, 5.0);
        checkNear(r.w_m[im] * 1e3, -16.0751028807, 1e-6, "V-001 w_mid (mm)");
        checkNear(r.M_Nm[im] / 1e3, 250.0, 1e-6, "V-001 M_mid (kN.m)");
        checkNear(r.sigmaBottom_Pa[im] / 1e6, 13.8888888889, 1e-6, "V-001 sigma_bottom mid (MPa)");
        checkNear(r.sigmaTop_Pa[im] / 1e6, -13.8888888889, 1e-6, "V-001 sigma_top mid (MPa)");
        checkNear(sumReactions(r) / 1e3, 200.0, 1e-6, "V-001 sum reactions (kN)");
        check(r.balanceResidual <= 1e-9, "V-001 balance residual <= 1e-9", std::to_string(r.balanceResidual));
        checkNear(r.maxAbsW_m * 1e3, 16.0751028807, 1e-6, "V-001 max |w| (mm)");
        checkNear(r.maxAbsM_Nm / 1e3, 250.0, 1e-6, "V-001 max |M| (kN.m)");
        check(r.nodeCount == 11 && r.elemCount == 10 && r.dofFree == 20, "V-001 counts 11 nodes /10 elems/20 free DOF");
        std::printf("  V-001 elapsedMs=%.4f dofFree=%d balanceResidual=%.3e\n", r.elapsedMs, r.dofFree, r.balanceResidual);
        check(r.elapsedMs < 50.0, "V-001 solve elapsed < 50 ms");

        // V-004-style reuse same model? no; safety limits check here:
        p.material.allowStress_MPa = 10.0; p.allowDeflectionRatio = 400.0;
        SolveResult rl = sol.solve(p, "Q");
        check(rl.status == ErrorCode::Ok, "limit case solve status", rl.message);
        check(rl.safety.hasStressLimit && !rl.safety.stressOk, "sigma 13.889 > 10 => stress not ok");
        check(rl.safety.hasDeflectionLimit && rl.safety.deflectionOk, "w 16.075 mm < 25 mm => deflection ok");
        check(!rl.safety.allOk, "overall not ok when stress exceeds");
        p.material.allowStress_MPa = 15.0;
        rl = sol.solve(p, "Q");
        check(rl.safety.stressOk && rl.safety.allOk, "sigma 13.889 < 15 => ok");
        p.material.allowStress_MPa = 0.0; p.allowDeflectionRatio = 0.0;
        rl = sol.solve(p, "Q");
        check(!rl.safety.hasStressLimit && !rl.safety.hasDeflectionLimit, "no limits set => has* false");
    }

    // ---------------- V-002: simply supported, L=10, mid point 100 kN, n=10 ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.n_elem_per_m = 1.0;
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase c; c.name = "P"; c.point = {{5.0, 100.0}}; p.basicCases = {c};
        SolveResult r = sol.solve(p, "P");
        check(r.status == ErrorCode::Ok, "V-002 solve status", r.message);
        int im = nodeAt(r, 5.0);
        checkNear(r.w_m[im] * 1e3, -12.8600823045, 1e-6, "V-002 w_mid (mm)");
        checkNear(r.M_Nm[im] / 1e3, 250.0, 1e-6, "V-002 M_mid (kN.m)");
        checkNear(r.sigmaBottom_Pa[im] / 1e6, 13.8888888889, 1e-6, "V-002 sigma_bottom mid (MPa)");
        checkNear(sumReactions(r) / 1e3, 100.0, 1e-6, "V-002 sum reactions (kN)");
        checkNear(r.V_N[im] / 1e3, 50.0, 1e-6, "V-002 shear left at mid (kN)");
        double vr = 0; double best = 1e9;
        for (const auto& s : r.samples) if (s.x_m > 5.0 + 1e-9 && s.x_m - 5.0 < best) { best = s.x_m - 5.0; vr = s.V_N; }
        checkNear(vr / 1e3, -50.0, 1e-6, "V-002 shear right after mid (kN)");
        std::printf("  V-002 elapsedMs=%.4f balanceResidual=%.3e\n", r.elapsedMs, r.balanceResidual);
    }

    // ---------------- V-003: cantilever L=5, free tip point 50 kN, n=10 ----------------
    {
        Project p = baseProject(); p.spans_m = {5.0}; p.n_elem_per_m = 2.0; // 10 elems
        p.supports = {{0.0, SupportType::Fixed}};
        BasicLoadCase c; c.name = "P"; c.point = {{5.0, 50.0}}; p.basicCases = {c};
        SolveResult r = sol.solve(p, "P");
        check(r.status == ErrorCode::Ok, "V-003 solve status", r.message);
        const int nLast = int(r.w_m.size()) - 1;
        checkNear(r.w_m[nLast] * 1e3, -12.8600823045, 1e-6, "V-003 w_tip (mm)");
        checkNear(r.M_Nm[0] / 1e3, -250.0, 1e-6, "V-003 M_root (kN.m)");
        checkNear(r.sigmaTop_Pa[0] / 1e6, 13.8888888889, 1e-6, "V-003 sigma_top root (MPa)");
        checkNear(r.sigmaBottom_Pa[0] / 1e6, -13.8888888889, 1e-6, "V-003 sigma_bottom root (MPa)");
        check(r.elemCount == 10 && r.nodeCount == 11, "V-003 node/elem count 11/10");
        checkNear(sumReactions(r) / 1e3, 50.0, 1e-6, "V-003 reaction vertical (kN)");
        checkNear(sumReactions(r, true) / 1e3, 250.0, 1e-6, "V-003 reaction moment (kN.m, CCW +)");
        checkNear(r.theta[nLast], -0.003858024691, 1e-6, "V-003 tip rotation (rad)");
        std::printf("  V-003 elapsedMs=%.4f balanceResidual=%.3e\n", r.elapsedMs, r.balanceResidual);
    }

    // ---------------- V-004: two-span continuous 2x10, full UDL 20 kN/m, 40 elems ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0, 10.0}; p.n_elem_per_m = 2.0; // 40 elems
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}, {20.0, SupportType::Roller}};
        BasicLoadCase q; q.name = "Q"; q.udl = {{0.0, 20.0, 20.0}}; p.basicCases = {q};
        SolveResult r = sol.solve(p, "Q");
        check(r.status == ErrorCode::Ok, "V-004 solve status", r.message);
        int im = nodeAt(r, 10.0);
        checkNear(r.M_Nm[im] / 1e3, -250.0, 1e-6, "V-004 M_B station (kN.m)");
        std::vector<double> Rv;
        for (auto& x : r.reactions) if (!x.isMoment) Rv.push_back(x.value / 1e3);
        check(Rv.size() == 3, "V-004 reaction count 3");
        if (Rv.size() == 3)
        {
            checkNear(Rv[0], 75.0, 1e-6, "V-004 R_A (kN)");
            checkNear(Rv[1], 250.0, 1e-6, "V-004 R_B (kN)");
            checkNear(Rv[2], 75.0, 1e-6, "V-004 R_C (kN)");
        }
        checkNear(r.maxAbsW_m * 1e3, 6.68656988374, 1e-4, "V-004 max |w| (mm) n=40");
        checkNear(r.maxAbsM_Nm / 1e3, 250.0, 1e-6, "V-004 max |M| (kN.m)");
        std::printf("  V-004 elapsedMs=%.4f dofFree=%d balanceResidual=%.3e xMaxW=%.5f w_max=%.7f mm\n",
                    r.elapsedMs, r.dofFree, r.balanceResidual, r.xAtMaxW_m, r.maxAbsW_m * 1e3);
    }

    // ---------------- combination linear superposition ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.n_elem_per_m = 1.0;
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase q; q.name = "Q"; q.udl = {{0.0, 10.0, 20.0}};
        BasicLoadCase c; c.name = "P"; c.point = {{5.0, 100.0}};
        CombineLoadCase comb; comb.name = "C"; comb.factors = {{"Q", 1.2}, {"P", 1.4}};
        p.basicCases = {q, c}; p.combineCases = {comb};
        SolveResult rq = sol.solve(p, "Q"); SolveResult rp = sol.solve(p, "P"); SolveResult rc = sol.solve(p, "C");
        check(rc.status == ErrorCode::Ok, "combination solve status", rc.message);
        const int im = nodeAt(rq, 5.0);
        checkNear(rc.w_m[im] * 1e3, 1.2 * rq.w_m[im] * 1e3 + 1.4 * rp.w_m[im] * 1e3, 1e-9, "combination w_mid superposition (mm)");
        checkNear(rc.M_Nm[im] / 1e3, 1.2 * rq.M_Nm[im] / 1e3 + 1.4 * rp.M_Nm[im] / 1e3, 1e-9, "combination M_mid superposition (kN.m)");
    }

    // ---------------- boundary: cantilever with a single element ----------------
    {
        Project p = baseProject(); p.spans_m = {5.0}; p.n_elem_per_m = 0.2; // ceil(5/5) = 1 element
        p.supports = {{0.0, SupportType::Fixed}};
        BasicLoadCase c; c.name = "P"; c.point = {{5.0, 50.0}}; p.basicCases = {c};
        SolveResult r = sol.solve(p, "P");
        check(r.status == ErrorCode::Ok, "boundary n=1 cantilever solve status", r.message);
        check(r.elemCount == 1, "boundary n=1 => exactly 1 element", std::to_string(r.elemCount));
        checkNear(r.w_m.back() * 1e3, -12.8600823045, 1e-6, "boundary n=1 tip deflection (mm)");
        check(r.balanceResidual <= 1e-9, "boundary n=1 balance residual");
        p.n_elem_per_m = 0.0;
        SolveResult bad = sol.solve(p, "P");
        check(bad.status == ErrorCode::E002_InvalidParameter, "E002 n_elem_per_m=0 invalid");
    }

    // ---------------- convergence: V-001 n=2..100, V-004 n=20..80 ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0};
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase q; q.name = "Q"; q.udl = {{0.0, 10.0, 20.0}}; p.basicCases = {q};
        for (double n : {2.0, 4.0, 10.0, 20.0, 40.0, 100.0})
        {
            p.n_elem_per_m = n / 10.0; // L=10 -> n elements
            SolveResult r = sol.solve(p, "Q");
            check(r.status == ErrorCode::Ok && r.elemCount == int(n), "V-001 convergence n=" + std::to_string(int(n)), r.message);
            checkNear(r.w_m[nodeAt(r, 5.0)] * 1e3, -16.0751028807, 1e-6, "V-001 w_mid n=" + std::to_string(int(n)));
            checkNear(r.M_Nm[nodeAt(r, 5.0)] / 1e3, 250.0, 1e-6, "V-001 M_mid n=" + std::to_string(int(n)));
            if (int(n) == 100) std::printf("  V-001 n=100 elapsedMs=%.4f dofFree=%d balanceResidual=%.3e\n", r.elapsedMs, r.dofFree, r.balanceResidual);
        }
        Project p4 = baseProject(); p4.spans_m = {10.0, 10.0};
        p4.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}, {20.0, SupportType::Roller}};
        BasicLoadCase q4; q4.name = "Q"; q4.udl = {{0.0, 20.0, 20.0}}; p4.basicCases = {q4};
        for (double nPerSpan : {10.0, 20.0, 40.0, 80.0})
        {
            p4.n_elem_per_m = nPerSpan / 10.0;
            SolveResult r = sol.solve(p4, "Q");
            check(r.status == ErrorCode::Ok, "V-004 convergence status", r.message);
            checkNear(r.M_Nm[nodeAt(r, 10.0)] / 1e3, -250.0, 1e-6, "V-004 M_B n/span=" + std::to_string(int(nPerSpan)));
            checkNear(r.maxAbsW_m * 1e3, 6.68656988374, 1e-4, "V-004 max|w| n/span=" + std::to_string(int(nPerSpan)));
        }
    }

    // ---------------- safety: deflection limit L/400 vs L/1000 ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.n_elem_per_m = 1.0;
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase q; q.name = "Q"; q.point = {{5.0, 100.0}}; p.basicCases = {q};
        p.material.allowStress_MPa = 15.0; p.allowDeflectionRatio = 1000.0;
        SolveResult r = sol.solve(p, "Q");
        check(r.safety.hasDeflectionLimit && !r.safety.deflectionOk, "V-002 w=12.86 mm > 10 mm at L/1000");
    }

    // ---------------- self weight ----------------
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.n_elem_per_m = 1.0;
        p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
        BasicLoadCase sw; sw.name = "SW"; sw.selfWeight = true; p.basicCases = {sw};
        SolveResult r = sol.solve(p, "SW");
        check(r.status == ErrorCode::Ok, "self-weight solve status", r.message);
        // q = rho*A*g = 2500 * 0.18 * 9.81 = 4414.5 N/m; w_mid = -5 q L^4/(384 EI)
        const double expW = -5.0 * 4414.5 * 1e4 / (384.0 * 30e9 * 0.0054);
        int im = nodeAt(r, 5.0);
        checkNear(r.w_m[im], expW, 1e-6, "self-weight w_mid (m)");

        BasicLoadCase q; q.name = "Q"; q.udl = {{0.0, 10.0, 20.0}};
        CombineLoadCase comb; comb.name = "SWQ"; comb.factors = {{"SW", 1.2}, {"Q", 1.4}};
        p.basicCases = {sw, q}; p.combineCases = {comb};
        SolveResult rsw = sol.solve(p, "SW");
        SolveResult rq = sol.solve(p, "Q");
        SolveResult rcomb = sol.solve(p, "SWQ");
        check(rcomb.status == ErrorCode::Ok, "self-weight combination solve status", rcomb.message);
        const int ic = nodeAt(rcomb, 5.0);
        checkNear(rcomb.w_m[ic], 1.2 * rsw.w_m[ic] + 1.4 * rq.w_m[ic], 1e-9,
                  "self-weight combination w_mid superposition (m)");
    }

    // ---------------- errors ----------------
    auto expectErr = [&](const Project& p, const std::string& cn, ErrorCode want, const std::string& name)
    {
        SolveResult r = sol.solve(p, cn);
        const bool ok = (r.status == want);
        check(ok, name, "got status=" + std::to_string(int(r.status)) + " msg=" + r.message);
        std::printf("   -> %s\n", r.message.c_str());
    };
    {
        Project p = baseProject(); p.spans_m = {}; p.supports = {{0, SupportType::Roller}}; BasicLoadCase q; q.name="Q"; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E001_ModelIncomplete, "E001 missing spans");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0, SupportType::Roller}}; BasicLoadCase q; q.name="Q"; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E004_Unconstrained, "E004 single vertical support mechanism");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}}; BasicLoadCase q; q.name="Q"; p.basicCases={q};
        expectErr(p, "NOPE", ErrorCode::E001_ModelIncomplete, "E001 case not found");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; q.udl = {{12.0, 13.0, 20.0}}; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E003_InvalidLoad, "E003 UDL beyond L");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; q.udl = {{8.0, 2.0, 20.0}}; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E003_InvalidLoad, "E003 UDL reversed interval x1>x2");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; q.name="Q"; q.point = {{5.0, 100.0}}; p.basicCases={q};
        CombineLoadCase comb; comb.name="C"; comb.factors = {{"MISSING", 1.2}}; p.combineCases={comb};
        expectErr(p, "C", ErrorCode::E003_InvalidLoad, "E003 combination references missing case");
    }
    {
        Project p = baseProject(); p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; q.point={{5.0,100.0}}; p.basicCases={q};
        // same basic case twice with opposite coefficients -> net zero response
        CombineLoadCase comb; comb.name="C"; comb.factors = {{"Q", 1.2}, {"Q", -1.2}}; p.combineCases={comb};
        SolveResult r = sol.solve(p, "C");
        check(r.status == ErrorCode::Ok, "combination with zero net factor solves", r.message);
        check(r.maxAbsM_Nm < 1e-6 && r.maxAbsW_m < 1e-12, "zero-factor combination gives zero response");
    }
    {
        Project p = baseProject(); p.material.E_GPa = 0.0; p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E002_InvalidParameter, "E002 E=0 invalid");
    }
    {
        Project p = baseProject(); p.section.b_m = -0.3; p.spans_m = {10.0}; p.supports = {{0.0, SupportType::Roller},{10.0,SupportType::Roller}};
        BasicLoadCase q; q.name="Q"; p.basicCases={q};
        expectErr(p, "Q", ErrorCode::E001_ModelIncomplete, "E001 section missing/invalid (b<=0)");
    }

    std::printf("\n==== %d passed, %d failed ====\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
