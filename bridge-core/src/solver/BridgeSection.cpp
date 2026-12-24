#include "BridgeSection.h"
#include <cmath>

namespace Bridge
{
    bool computeSectionProperties(const Section& in, Section& out, std::string& errField)
    {
        out = in;
        if (in.type == SectionType::Rect)
        {
            if (!(std::isfinite(in.b_m) && in.b_m > 0.0)) { errField = "section.b_m"; return false; }
            if (!(std::isfinite(in.h_m) && in.h_m > 0.0)) { errField = "section.h_m"; return false; }
            out.A_m2 = in.b_m * in.h_m;
            out.I_m4 = in.b_m * std::pow(in.h_m, 3) / 12.0;
            out.c_m = in.h_m / 2.0;
            out.W_m3 = out.I_m4 / out.c_m;
            return true;
        }
        // custom: A=0 allowed? keep positive requirements per design (custom value must be positive)
        if (!(std::isfinite(in.I_m4) && in.I_m4 > 0.0)) { errField = "section.I_m4"; return false; }
        if (!(std::isfinite(in.c_m) && in.c_m > 0.0)) { errField = "section.c_m"; return false; }
        if (!(std::isfinite(in.A_m2) && in.A_m2 > 0.0)) { errField = "section.A_m2"; return false; }
        out.W_m3 = out.I_m4 / out.c_m;
        return true;
    }

    double bendingStress(const Section& sec, double M_Nm)
    {
        if (!(sec.W_m3 > 0.0)) return std::nan("");
        return std::fabs(M_Nm) / sec.W_m3;
    }
}
