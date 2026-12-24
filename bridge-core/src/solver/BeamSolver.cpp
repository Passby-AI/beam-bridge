// BridgeCAE BeamSolver implementation (member 4: solver integration & calculation).
// Theory and sign convention: docs/solver-design.md sections 2.1-2.8.
// Euler-Bernoulli 2-node beam element (w1, theta1, w2, theta2). Linear elastic,
// small deformation, static, plane bending. x right, y up, loads downward positive
// in input and converted to negative nodal forces. w up positive; theta CCW positive;
// M sagging (bottom tension) positive; reaction force up positive, moment CCW positive.
#include "BeamSolver.h"
#include "BridgeModel.h"
#include "BridgeSection.h"

#include <Eigen/Dense>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <sstream>
#include <string>

namespace Bridge
{
    namespace
    {
        // ---------- tiny helpers ----------
        std::string fmt(double v, int prec = 12)
        {
            std::ostringstream os; os.precision(prec); os << v; return os.str();
        }

        // Hermite shape functions at xi in [0,1] -> [N1,N2,N3,N4]
        void shape(double xi, double Le, double N[4])
        {
            const double x2 = xi * xi, x3 = x2 * xi;
            N[0] = 1.0 - 3.0 * x2 + 2.0 * x3;
            N[1] = Le * (xi - 2.0 * x2 + x3);
            N[2] = 3.0 * x2 - 2.0 * x3;
            N[3] = Le * (-x2 + x3);
        }
        // second derivative wrt x: d2N/dx2 = (1/Le^2) d2N/dxi2
        void curvShape(double xi, double Le, double B[4])
        {
            const double k2 = (1.0 / (Le * Le));
            B[0] = (-6.0 + 12.0 * xi) * k2;
            B[1] = Le * (-4.0 + 6.0 * xi) * k2;
            B[2] = (6.0 - 12.0 * xi) * k2;
            B[3] = Le * (-2.0 + 6.0 * xi) * k2;
        }
        // third derivative wrt x (for shear sign checks): (1/Le^3) d3N/dxi3
        // Kept for reference/tests; not used by the sample recovery (which uses element equilibrium).
        inline void shearShape(double /*xi*/, double Le, double C[4])
        {
            const double k3 = 1.0 / (Le * Le * Le);
            C[0] = 12.0 * k3;
            C[1] = 6.0 * Le * k3;
            C[2] = -12.0 * k3;
            C[3] = 6.0 * Le * k3;
        }

        struct LoadCaseResolved
        {
            std::string name;
            bool isCombined = false;
            std::vector<PointLoad> points; // downward kN
            std::vector<UDL> udls;         // downward kN/m
            bool selfWeight = false;
            double factor = 1.0;           // for nested/combined (not used for basic direct)
        };

        // Per-element distributed downward load (N/m) constant within each element.
        // Returns qDown[e] (N/m, positive downward).
        void elementDistributedLoads(const std::vector<double>& xs, const std::vector<UDL>& udls,
                                     double qSwDown_N_per_m, std::vector<double>& qDown)
        {
            const int ne = int(xs.size()) - 1;
            qDown.assign(ne, 0.0);
            for (int e = 0; e < ne; ++e)
            {
                const double xm = 0.5 * (xs[e] + xs[e + 1]);
                double q = 0.0;
                for (const auto& u : udls)
                {
                    // whole-element coverage (endpoints are nodes by buildMesh); test midpoint is safe
                    if (xm > u.x1_m - 1e-9 && xm < u.x2_m + 1e-9) q += u.q_kN_per_m * 1e3;
                }
                qDown[e] = q + qSwDown_N_per_m;
            }
        }

        // Resolve a load case by name into direct basic or a linear combination of basics.
        // Combined cases only reference basic cases (no nested references) and coefficients
        // must be finite. Missing/ambiguous/empty combination -> error.
        bool resolveCase(const Project& p, const std::string& caseName,
                         LoadCaseResolved& out, ErrorCode& code, std::string& message)
        {
            out = LoadCaseResolved(); out.name = caseName;
            const BasicLoadCase* basic = nullptr;
            for (const auto& b : p.basicCases)
                if (b.name == caseName) { basic = &b; break; }
            if (basic)
            {
                out.isCombined = false;
                out.points = basic->point;
                out.udls = basic->udl;
                out.selfWeight = basic->selfWeight;
                return true;
            }
            const CombineLoadCase* comb = nullptr;
            for (const auto& c : p.combineCases)
                if (c.name == caseName) { comb = &c; break; }
            if (!comb)
            {
                code = ErrorCode::E001_ModelIncomplete;
                message = "load case not found: " + caseName;
                return false;
            }
            if (comb->factors.empty())
            { code = ErrorCode::E003_InvalidLoad; message = "combination has no factors: " + caseName; return false; }
            out.isCombined = true;
            for (const auto& f : comb->factors)
            {
                if (!std::isfinite(f.factor))
                { code = ErrorCode::E003_InvalidLoad; message = "combination factor is not finite: " + f.caseName; return false; }
                const BasicLoadCase* ref = nullptr;
                for (const auto& b : p.basicCases)
                    if (b.name == f.caseName) { ref = &b; break; }
                if (!ref)
                {
                    bool isComb = false;
                    for (const auto& c2 : p.combineCases) if (c2.name == f.caseName) isComb = true;
                    code = ErrorCode::E003_InvalidLoad;
                    message = isComb ? ("nested combination references are not supported: " + f.caseName)
                                     : ("combination references missing case: " + f.caseName);
                    return false;
                }
                // linear combination: weighted sum of basis loads
                for (const auto& pt : ref->point) { PointLoad q = pt; q.P_kN *= f.factor; out.points.push_back(q); }
                for (const auto& u : ref->udl) { UDL q = u; q.q_kN_per_m *= f.factor; out.udls.push_back(q); }
                if (ref->selfWeight) out.selfWeight = true;
            }
            return true;
        }
    }

    bool BeamSolver::validate(const Project& p, const std::string& caseName,
                              ErrorCode& code, std::string& message)
    {
        code = ErrorCode::Ok; message.clear();
        // --- model completeness ---
        if (p.spans_m.empty())
        { code = ErrorCode::E001_ModelIncomplete; message = "spans missing"; return false; }
        if (p.supports.empty())
        { code = ErrorCode::E004_Unconstrained; message = "no supports"; return false; }
        if (p.material.E_GPa <= 0.0 || !std::isfinite(p.material.E_GPa))
        { code = ErrorCode::E002_InvalidParameter; message = "E must be > 0 and finite"; return false; }
        if (!(std::isfinite(p.material.rho_kg_m3) && p.material.rho_kg_m3 >= 0.0))
        { code = ErrorCode::E002_InvalidParameter; message = "density must be >= 0 and finite"; return false; }
        if (p.basicCases.empty())
        { code = ErrorCode::E001_ModelIncomplete; message = "no load case defined"; return false; }
        Section sec; std::string ef;
        if (!computeSectionProperties(p.section, sec, ef))
        { code = ErrorCode::E001_ModelIncomplete; message = "section missing or invalid: " + ef; return false; }
        double L = 0.0;
        for (double s : p.spans_m)
        {
            if (!(std::isfinite(s) && s > 0.0)) { code = ErrorCode::E002_InvalidParameter; message = "invalid span length"; return false; }
            L += s;
        }
        // --- supports ---
        for (const auto& sup : p.supports)
        {
            if (!(std::isfinite(sup.x_m) && sup.x_m >= 0.0 && sup.x_m <= L))
            { code = ErrorCode::E003_InvalidLoad; message = "support x outside [0,L]"; return false; }
        }
        // --- basic load checks ---
        for (const auto& b : p.basicCases)
        {
            if (b.name.empty()) { code = ErrorCode::E001_ModelIncomplete; message = "load case without name"; return false; }
            for (const auto& pt : b.point)
            {
                if (!(std::isfinite(pt.P_kN) && std::isfinite(pt.x_m) && pt.x_m >= 0.0 && pt.x_m <= L))
                { code = ErrorCode::E003_InvalidLoad; message = "point load invalid or outside [0,L] in case " + b.name; return false; }
            }
            for (const auto& u : b.udl)
            {
                if (!(std::isfinite(u.x1_m) && std::isfinite(u.x2_m) && std::isfinite(u.q_kN_per_m)) ||
                    u.x1_m < 0.0 || u.x2_m > L || !(u.x1_m < u.x2_m) )
                { code = ErrorCode::E003_InvalidLoad; message = "UDL interval invalid in case " + b.name; return false; }
            }
            if (b.selfWeight && !(std::isfinite(p.material.rho_kg_m3) && p.material.rho_kg_m3 > 0.0))
            {
                if (!(p.material.rho_kg_m3 > 0.0))
                { code = ErrorCode::E002_InvalidParameter; message = "selfWeight requires density > 0"; return false; }
            }
        }
        // --- case resolution ---
        LoadCaseResolved rc;
        if (!resolveCase(p, caseName, rc, code, message)) return false;
        for (const auto& pt : rc.points)
        {
            if (!(std::isfinite(pt.P_kN) && std::isfinite(pt.x_m)))
            { code = ErrorCode::E003_InvalidLoad; message = "combination produces non-finite point load"; return false; }
        }
        for (const auto& u : rc.udls)
        {
            if (!(std::isfinite(u.x1_m) && std::isfinite(u.x2_m) && std::isfinite(u.q_kN_per_m) && std::isfinite(u.q_kN_per_m)))
            { code = ErrorCode::E003_InvalidLoad; message = "combination produces non-finite UDL"; return false; }
        }
        return true;
    }

    SolveResult BeamSolver::solve(const Project& project, const std::string& caseName) const
    {
        using Clock = std::chrono::steady_clock;
        const auto t0 = Clock::now();
        SolveResult res;
        res.caseName = caseName;

        ErrorCode code = ErrorCode::Ok; std::string msg;
        if (!validate(project, caseName, code, msg))
        { res.status = code; res.message = msg; res.elapsedMs = 0.0; return res; }

        // ---- resolve inputs ----
        LoadCaseResolved rc;
        if (!resolveCase(project, caseName, rc, code, msg)) { res.status = code; res.message = msg; return res; }
        Section sec;
        std::string ef;
        if (!computeSectionProperties(project.section, sec, ef))
        { res.status = ErrorCode::E001_ModelIncomplete; res.message = "section invalid: " + ef; return res; }
        Mesh mesh;
        if (!buildMesh(project, mesh, code, msg)) { res.status = code; res.message = msg; return res; }

        const double E = project.material.E_GPa * 1e9; // Pa
        const double EI = E * sec.I_m4;
        const size_t nn = mesh.xs.size();
        const size_t ne = nn - 1;
        const int ndof = int(2 * nn);
        res.nodeX_m = mesh.xs;
        res.nodeCount = int(nn); res.elemCount = int(ne);
        res.dofTotal = ndof; res.L_m = mesh.L_m;

        // Self weight: uniform downward line load rho*A*g (N/m), applied once for cases with selfWeight.
        const double qSw = rc.selfWeight ? project.material.rho_kg_m3 * (sec.type == SectionType::Rect ? sec.A_m2 : project.section.A_m2) * project.g_m_s2 : 0.0;
        if (rc.selfWeight && !(qSw > 0.0) && project.material.rho_kg_m3 > 0.0)
        { /* only possible with zero A, rejected in computeSectionProperties */ }

        std::vector<double> qDown; // N/m per element, downward positive
        elementDistributedLoads(mesh.xs, rc.udls, qSw, qDown);

        // ---- assemble K (dense; course sizes are small) and F ----
        Eigen::MatrixXd K = Eigen::MatrixXd::Zero(ndof, ndof);
        Eigen::VectorXd F = Eigen::VectorXd::Zero(ndof);
        for (size_t e = 0; e < ne; ++e)
        {
            const double le = mesh.xs[e + 1] - mesh.xs[e];
            if (!(le > 0.0)) { res.status = ErrorCode::E002_InvalidParameter; res.message = "zero length element"; return res; }
            const int dofs[4] = { int(2 * e), int(2 * e + 1), int(2 * e + 2), int(2 * e + 3) };
            const double c = EI / (le * le * le);
            const double ke[4][4] = {
                { 12.0 * c, 6.0 * c * le, -12.0 * c, 6.0 * c * le },
                { 6.0 * c * le, 4.0 * c * le * le, -6.0 * c * le, 2.0 * c * le * le },
                { -12.0 * c, -6.0 * c * le, 12.0 * c, -6.0 * c * le },
                { 6.0 * c * le, 2.0 * c * le * le, -6.0 * c * le, 4.0 * c * le * le } };
            for (int a = 0; a < 4; ++a)
                for (int b = 0; b < 4; ++b)
                    K(dofs[a], dofs[b]) += ke[a][b];
            // consistent nodal loads for downward q: q_y = -qDown -> negative vertical forces
            const double qd = qDown[e]; // N/m downward positive
            F(dofs[0]) += -qd * le / 2.0;
            F(dofs[1]) += -qd * le * le / 12.0;
            F(dofs[2]) += -qd * le / 2.0;
            F(dofs[3]) += +qd * le * le / 12.0;
        }
        // point loads: downward P at node -> F_y -= P
        for (const auto& pt : rc.points)
        {
            const int idx = findNode(mesh.xs, pt.x_m);
            if (idx < 0) { res.status = ErrorCode::E003_InvalidLoad; res.message = "point load position is not a node"; return res; }
            F(2 * idx) += -pt.P_kN * 1e3;
        }

        // ---- constraints ----
        std::vector<int> fixedDof;
        for (size_t i = 0; i < nn; ++i)
        {
            if (mesh.supportType[i] == 1) fixedDof.push_back(int(2 * i));
            else if (mesh.supportType[i] == 2) { fixedDof.push_back(int(2 * i)); fixedDof.push_back(int(2 * i + 1)); }
        }
        if (fixedDof.empty())
        { res.status = ErrorCode::E004_Unconstrained; res.message = "no support constraints defined"; return res; }
        std::vector<char> isFixed(ndof, 0);
        for (int d : fixedDof) isFixed[d] = 1;
        std::vector<int> freeDof;
        for (int d = 0; d < ndof; ++d) if (!isFixed[d]) freeDof.push_back(d);
        res.dofFree = int(freeDof.size());
        if (freeDof.empty())
        { res.status = ErrorCode::E004_Unconstrained; res.message = "all DOF constrained; no free degrees"; return res; }

        // ---- solve K_ff u_f = F_f ----
        const Eigen::Index nf = Eigen::Index(freeDof.size());
        Eigen::MatrixXd Kff(nf, nf);
        Eigen::VectorXd Ff(nf);
        for (int a = 0; a < nf; ++a)
        {
            Ff(a) = F(freeDof[a]);
            for (int b = 0; b < nf; ++b) Kff(a, b) = K(freeDof[a], freeDof[b]);
        }
        Eigen::VectorXd u = Eigen::VectorXd::Zero(ndof);
        Eigen::FullPivLU<Eigen::MatrixXd> lu(Kff);
        if (lu.rank() < nf || !lu.isInvertible())
        {
            res.status = ErrorCode::E004_Unconstrained;
            res.message = "stiffness matrix is singular/rank deficient (mechanism or insufficient constraints); "
                          "rank=" + std::to_string(lu.rank()) + " freeDOF=" + std::to_string(nf);
            return res;
        }
        Eigen::VectorXd uf = lu.solve(Ff);
        double maxAbsU = 0.0;
        for (int a = 0; a < nf; ++a)
        {
            if (!std::isfinite(uf(a))) { res.status = ErrorCode::E005_SolveFailed; res.message = "non-finite displacement from solver"; return res; }
            maxAbsU = std::max(maxAbsU, std::fabs(uf(a)));
        }
        if (maxAbsU > 1e8)
        { res.status = ErrorCode::E005_SolveFailed; res.message = "displacement is implausibly large (ill-conditioned system)"; return res; }
        for (int a = 0; a < nf; ++a) u(freeDof[a]) = uf(a);

        // residual check ||Kff*uf - Ff|| / ||Ff||
        if (Ff.norm() > 0.0)
        {
            const double rel = (Kff * uf - Ff).norm() / Ff.norm();
            if (!(rel <= 1e-8) || !std::isfinite(rel))
            { res.status = ErrorCode::E005_SolveFailed; res.message = "linear system residual too large: " + fmt(rel); return res; }
        }

        // ---- recover nodal results ----
        res.w_m.resize(nn); res.theta.resize(nn); res.M_Nm.assign(nn, 0.0); res.V_N.assign(nn, 0.0);
        res.sigmaBottom_Pa.assign(nn, 0.0); res.sigmaTop_Pa.assign(nn, 0.0);
        for (size_t i = 0; i < nn; ++i) { res.w_m[i] = u(int(2 * i)); res.theta[i] = u(int(2 * i + 1)); }

        // element end forces f_int = ke*de - fe (all N, N.m) and nodal M/V contributions.
        // M_left = -f_int[1], M_right = +f_int[3]; V_left = +f_int[0], V_right = -f_int[2] (N, up-oriented).
        std::vector<double> VL(ne), VR(ne), ML(ne), MR(ne);
        for (size_t e = 0; e < ne; ++e)
        {
            const double le = mesh.xs[e + 1] - mesh.xs[e];
            const double c = EI / (le * le * le);
            const double ke[4][4] = {
                { 12.0 * c, 6.0 * c * le, -12.0 * c, 6.0 * c * le },
                { 6.0 * c * le, 4.0 * c * le * le, -6.0 * c * le, 2.0 * c * le * le },
                { -12.0 * c, -6.0 * c * le, 12.0 * c, -6.0 * c * le },
                { 6.0 * c * le, 2.0 * c * le * le, -6.0 * c * le, 4.0 * c * le * le } };
            const double qd = qDown[e];
            const double fe[4] = { -qd * le / 2.0, -qd * le * le / 12.0, -qd * le / 2.0, +qd * le * le / 12.0 };
            const double de[4] = { u(int(2 * e)), u(int(2 * e + 1)), u(int(2 * e + 2)), u(int(2 * e + 3)) };
            double fint[4] = { 0, 0, 0, 0 };
            for (int a = 0; a < 4; ++a)
            {
                for (int b = 0; b < 4; ++b) fint[a] += ke[a][b] * de[b];
                fint[a] -= fe[a];
            }
            VL[e] = fint[0]; VR[e] = -fint[2];
            ML[e] = -fint[1]; MR[e] = fint[3];
        }
        // node internal forces: left element's right end for interior nodes; ends take one side.
        for (size_t i = 0; i < nn; ++i)
        {
            double M = 0.0, V = 0.0;
            if (i > 0) { M = MR[i - 1]; V = VR[i - 1]; }       // right end of left element
            else { M = ML[0]; V = VL[0]; }
            if (i == nn - 1) { M = MR[ne - 1]; V = VR[ne - 1]; }
            // At concentrated point loads shear jumps: V_N keeps left limit when i>0.
            res.M_Nm[i] = M; res.V_N[i] = V;
            res.sigmaBottom_Pa[i] = M / sec.W_m3;     // bottom tension positive
            res.sigmaTop_Pa[i] = -M / sec.W_m3;       // top tension positive
        }
        // Recover reactions from K*u - F for fixed DOFs (upward force positive; CCW moment positive).
        for (int d : fixedDof)
        {
            const double R = K.row(d).dot(u) - F(d);
            Reaction r; r.node = d / 2; r.x_m = mesh.xs[d / 2]; r.isMoment = (d % 2 == 1); r.value = R;
            res.reactions.push_back(r);
        }

        // ---- samples per element (21 per element including both ends) ----
        const int nsub = 20;
        for (size_t e = 0; e < ne; ++e)
        {
            const double le = mesh.xs[e + 1] - mesh.xs[e];
            const double qd = qDown[e];
            const double de[4] = { u(int(2 * e)), u(int(2 * e + 1)), u(int(2 * e + 2)), u(int(2 * e + 3)) };
            for (int k = 0; k <= nsub; ++k)
            {
                const double xi = double(k) / nsub;
                const double x = mesh.xs[e] + xi * le;
                double N[4]; shape(xi, le, N);
                const double w = N[0] * de[0] + N[1] * de[1] + N[2] * de[2] + N[3] * de[3];
                // derivative of shape: N1'=(-6xi+6xi^2)/Le, N2'=1-4xi+3xi^2, N3'=(6xi-6xi^2)/Le, N4'=-2xi+3xi^2
                const double dN[4] = { (-6.0 * xi + 6.0 * xi * xi) / le, 1.0 - 4.0 * xi + 3.0 * xi * xi,
                                       (6.0 * xi - 6.0 * xi * xi) / le, -2.0 * xi + 3.0 * xi * xi };
                const double theta = dN[0] * de[0] + dN[1] * de[1] + dN[2] * de[2] + dN[3] * de[3];
                // Internal bending moment and shear from element equilibrium (exact for
                // element-constant q): a cubic Hermite displacement approximation is exact at
                // nodes/end forces, but EI*w'' inside an element with distributed load differs
                // by up to q*Le^2/12; do not use EI*w'' for sampled M.
                const double dx = x - mesh.xs[e];
                const double M = ML[e] + VL[e] * dx - 0.5 * qd * dx * dx;
                const double V = VL[e] - qd * dx; // V_right = V_left - q*Le
                Sample s; s.x_m = x; s.w_m = w; s.theta = theta; s.M_Nm = M; s.V_N = V; s.VRight_N = V;
                s.sigmaBottom_Pa = M / sec.W_m3; s.sigmaTop_Pa = -M / sec.W_m3;
                res.samples.push_back(s);
            }
        }
        // Node shear limit convention:
        //   res.V_N[i] : left-hand limit at node i (from element i-1), except node 0 uses element 0's left value.
        //   samples     : each element's samples in order; at a shared node the earlier (left) element's
        //                 last sample is the left limit and the next element's first sample is the right limit.
        //   res.samples[k].V_N is the local (single-sided) value; VRight_N is not used (equals V_N).
        // At concentrated point loads the shear has a finite jump; both limits remain accessible.

        // ---- extrema over nodes + samples ----
        auto considerW = [&](double w, double x) { if (std::fabs(w) > res.maxAbsW_m + 1e-15) { res.maxAbsW_m = std::fabs(w); res.xAtMaxW_m = x; } };
        auto considerM = [&](double M, double x) { if (std::fabs(M) > res.maxAbsM_Nm + 1e-12) { res.maxAbsM_Nm = std::fabs(M); res.xAtMaxM_m = x; } };
        auto considerS = [&](double S, double x) { if (std::fabs(S) > res.maxAbsSigma_Pa + 1e-6) { res.maxAbsSigma_Pa = std::fabs(S); res.xAtMaxSigma_m = x; } };
        auto considerV = [&](double V, double x) { if (std::fabs(V) > res.maxAbsV_N + 1e-9) { res.maxAbsV_N = std::fabs(V); res.xAtMaxV_m = x; } };
        res.maxAbsW_m = 0.0; res.maxAbsM_Nm = 0.0; res.maxAbsSigma_Pa = 0.0; res.maxAbsV_N = 0.0;
        for (size_t i = 0; i < nn; ++i)
        {
            considerW(res.w_m[i], mesh.xs[i]);
            considerM(res.M_Nm[i], mesh.xs[i]);
            considerM(res.sigmaBottom_Pa[i] * sec.W_m3, mesh.xs[i]);
            considerV(res.V_N[i], mesh.xs[i]);
        }
        for (const auto& s : res.samples)
        {
            considerW(s.w_m, s.x_m); considerM(s.M_Nm, s.x_m); considerS(s.sigmaBottom_Pa, s.x_m); considerV(s.V_N, s.x_m);
        }
        // sigma maxima from samples already considers |M|/W; ensure consistency
        res.maxAbsSigma_Pa = res.maxAbsM_Nm / sec.W_m3;
        res.xAtMaxSigma_m = res.xAtMaxM_m;

        // ---- balance check: sum vertical reactions upward vs total downward applied load ----
        double sumR = 0.0, sumDown = 0.0, sumLoadMoment = 0.0;
        for (const auto& r : res.reactions) if (!r.isMoment) sumR += r.value;
        for (const auto& pt : rc.points) sumDown += pt.P_kN * 1e3;
        for (size_t e = 0; e < ne; ++e) { sumDown += qDown[e] * (mesh.xs[e + 1] - mesh.xs[e]); }
        // moment about x=0 (CCW positive: upward force at +x gives +; downward at +x gives -)
        double sumReactionMoments = 0.0;
        for (const auto& r : res.reactions) { if (r.isMoment) sumReactionMoments += r.value; else sumReactionMoments += r.value * r.x_m; }
        for (const auto& pt : rc.points) sumLoadMoment += -pt.P_kN * 1e3 * pt.x_m;
        for (size_t e = 0; e < ne; ++e)
        {
            const double le = mesh.xs[e + 1] - mesh.xs[e];
            const double qd = qDown[e];
            sumLoadMoment += -qd * le * 0.5 * (mesh.xs[e] + mesh.xs[e + 1]); // downward load at element centroid (consistent load: also moments)
            // consistent nodal loads moment contribution about origin equals integral x * (-q) dx plus end moments cancel pair; use element resultant at centroid (exact for constant q).
        }
        res.balanceResidual = (sumDown != 0.0) ? std::fabs(sumR - sumDown) / std::fabs(sumDown) : std::fabs(sumR);
        const double totalMomentScale = std::fabs(sumLoadMoment) + std::fabs(sumReactionMoments) + 1e-9 * sumDown * mesh.L_m + 1e-12;
        const double momentResidual = std::fabs(sumReactionMoments + sumLoadMoment) / totalMomentScale;

        // ---- safety limits (only compare when limit set; otherwise "not set") ----
        const double allowSig = project.material.allowStress_MPa;
        if (std::isfinite(allowSig) && allowSig > 0.0)
        {
            res.safety.hasStressLimit = true;
            res.safety.stressOk = (res.maxAbsSigma_Pa <= allowSig * 1e6 * (1.0 + 1e-12));
        }
        if (std::isfinite(project.allowDeflectionRatio) && project.allowDeflectionRatio > 0.0)
        {
            res.safety.hasDeflectionLimit = true;
            const double allowW = mesh.L_m / project.allowDeflectionRatio;
            res.safety.deflectionOk = (res.maxAbsW_m <= allowW * (1.0 + 1e-12));
        }
        res.safety.allOk = (!res.safety.hasStressLimit || res.safety.stressOk) && (!res.safety.hasDeflectionLimit || res.safety.deflectionOk);
        if (!res.safety.hasStressLimit) res.warnings.push_back("stress limit not set");
        if (!res.safety.hasDeflectionLimit) res.warnings.push_back("deflection limit not set");
        if (project.allowDeflectionRatio > 0.0)
        {
            // Q-05: L/ratio uses total beam length L as documented in the draft; confirm at review
        }

        // sanity: residual & finite
        // Tolerance: force residual <=1e-6 required by design; observed dense-Eigen results are ~1e-10..1e-13 for n<=200.
        if (!std::isfinite(res.balanceResidual) || res.balanceResidual > 1e-6)
        {
            res.status = ErrorCode::E005_SolveFailed;
            res.message = "balance check failed: residual=" + fmt(res.balanceResidual) + " momentResidual=" + fmt(momentResidual);
            return res;
        }
        if (!std::isfinite(momentResidual) || momentResidual > 1e-6)
        {
            res.status = ErrorCode::E005_SolveFailed;
            res.message = "moment balance check failed: momentResidual=" + fmt(momentResidual);
            return res;
        }
        for (const auto& s : res.samples)
            if (!std::isfinite(s.w_m) || !std::isfinite(s.M_Nm) || !std::isfinite(s.V_N))
            { res.status = ErrorCode::E005_SolveFailed; res.message = "non-finite result in samples"; return res; }

        const auto t1 = Clock::now();
        res.elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        res.status = ErrorCode::Ok;
        res.message = "ok";
        return res;
    }
}
