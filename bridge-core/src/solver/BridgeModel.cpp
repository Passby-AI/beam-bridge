#include "BridgeModel.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

namespace Bridge
{
    int findNode(const std::vector<double>& xs, double x)
    {
        if (xs.empty()) return -1;
        const double tol = std::max(1e-7, 1e-9 * xs.back());
        auto it = std::lower_bound(xs.begin(), xs.end(), x - tol);
        int best = -1; double bd = std::numeric_limits<double>::infinity();
        for (; it != xs.end() && *it <= x + tol; ++it)
        {
            const double d = std::fabs(*it - x);
            if (d < bd) { bd = d; best = int(it - xs.begin()); }
        }
        return best;
    }

    bool buildMesh(const Project& p, Mesh& out, ErrorCode& code, std::string& message)
    {
        out = Mesh();
        if (p.spans_m.empty())
        { code = ErrorCode::E001_ModelIncomplete; message = "no spans defined"; return false; }
        double L = 0.0;
        for (double s : p.spans_m)
        {
            if (!(std::isfinite(s) && s > 0.0))
            { code = ErrorCode::E002_InvalidParameter; message = "span length must be finite and > 0"; return false; }
            L += s;
        }
        if (!(std::isfinite(L) && L > 0.0))
        { code = ErrorCode::E002_InvalidParameter; message = "total length invalid"; return false; }
        if (!(std::isfinite(p.n_elem_per_m) && p.n_elem_per_m > 0.0) || p.n_elem_per_m > 1e6)
        { code = ErrorCode::E002_InvalidParameter; message = "n_elem_per_m must be finite and > 0"; return false; }
        out.L_m = L;

        // Base uniform nodes along the full length from target element size.
        const double target = 1.0 / p.n_elem_per_m;
        std::vector<double> xs;
        // Add each span boundary first, then intermediate nodes inside each span, so
        // span ends are always nodes even if a span is not an integer multiple of target.
        double acc = 0.0;
        for (double s : p.spans_m) { acc += s; xs.push_back(acc); }
        {
            double start = 0.0;
            for (double s : p.spans_m)
            {
                int nseg = std::max(1, int(std::ceil(s / target - 1e-12)));
                for (int i = 1; i < nseg; ++i) xs.push_back(start + s * i / nseg);
                start += s;
            }
        }
        // Explicit positions that must be nodes
        std::vector<double> must;
        for (const auto& sup : p.supports)
        {
            if (!(std::isfinite(sup.x_m) && sup.x_m >= -1e-9 && sup.x_m <= L + 1e-9))
            { code = ErrorCode::E003_InvalidLoad; message = "support position outside [0,L]"; return false; }
            must.push_back(std::min(L, std::max(0.0, sup.x_m)));
        }
        for (const auto& bc : p.basicCases)
        {
            for (const auto& pt : bc.point)
            {
                if (!std::isfinite(pt.x_m)) { code = ErrorCode::E003_InvalidLoad; message = "point load x invalid"; return false; }
                must.push_back(std::min(L, std::max(0.0, pt.x_m)));
            }
            for (const auto& u : bc.udl)
            {
                if (std::isfinite(u.x1_m)) must.push_back(std::min(L, std::max(0.0, u.x1_m)));
                if (std::isfinite(u.x2_m)) must.push_back(std::min(L, std::max(0.0, u.x2_m)));
            }
        }
        for (double m : must) xs.push_back(m);
        std::sort(xs.begin(), xs.end());
        // dedupe with tolerance
        std::vector<double> uniq;
        for (double v : xs)
        {
            if (uniq.empty() || std::fabs(v - uniq.back()) > 1e-7)
                uniq.push_back(v);
        }
        if (!uniq.empty()) { uniq.front() = 0.0; uniq.back() = L; }
        if (uniq.size() < 2)
        { code = ErrorCode::E002_InvalidParameter; message = "mesh generation produced fewer than 2 nodes"; return false; }
        out.xs = uniq;
        out.nodes = int(uniq.size());
        out.elems = out.nodes - 1;
        out.supportType.assign(out.nodes, 0);
        for (const auto& sup : p.supports)
        {
            int idx = findNode(out.xs, sup.x_m);
            if (idx < 0) { code = ErrorCode::E004_Unconstrained; message = "support at x is not a node"; return false; }
            out.supportType[idx] = (sup.type == SupportType::Fixed) ? 2 : std::max(out.supportType[idx], 1);
        }
        code = ErrorCode::Ok; message.clear();
        return true;
    }
}
