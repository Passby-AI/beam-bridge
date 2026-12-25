#include "BridgeModelIO.h"
#include "Sha256.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Bridge
{
    namespace
    {
        using Json::Value;

        IoResult oneIssue(ErrorCode code, const std::string& field, const std::string& message)
        {
            IoResult r;
            r.issues.push_back(IoIssue{code, field, message});
            return r;
        }

        void addIssue(IoResult& r, ErrorCode code, const std::string& field,
                      const std::string& message)
        {
            r.issues.push_back(IoIssue{code, field, message});
        }

        bool isNum(const Value* v)
        {
            return v != nullptr && v->isNumber() && std::isfinite(v->asDouble());
        }

        bool checkAllowedKeys(const Value& obj, const std::vector<const char*>& allowed,
                              const std::string& path, IoResult& res)
        {
            bool ok = true;
            for (const auto& kv : obj.asObject())
            {
                if (std::find(allowed.begin(), allowed.end(), kv.first) == allowed.end())
                {
                    addIssue(res, ErrorCode::E006_BadFile, path.empty() ? kv.first : path + "." + kv.first,
                             "unsupported field for schema " + std::string(BridgeModelIO::SCHEMA_ID));
                    ok = false;
                }
            }
            return ok;
        }

        bool readNumber(const Value& obj, const char* key, const std::string& path,
                        double& out, IoResult& res, bool required = true,
                        double fallback = 0.0, bool positive = false,
                        bool nonNegative = false, double upper = 1e300)
        {
            const std::string field = path.empty() ? key : path + "." + key;
            const Value* v = obj.find(key);
            if (v == nullptr || v->isNull())
            {
                if (required)
                {
                    addIssue(res, ErrorCode::E001_ModelIncomplete, field, "missing required number");
                    return false;
                }
                out = fallback;
                return true;
            }
            if (!isNum(v))
            {
                addIssue(res, ErrorCode::E002_InvalidParameter, field, "must be a finite number");
                return false;
            }
            const double x = v->asDouble();
            if ((positive && x <= 0.0) || (nonNegative && x < 0.0) || x > upper)
            {
                addIssue(res, ErrorCode::E002_InvalidParameter, field, "number out of allowed range");
                return false;
            }
            out = x;
            return true;
        }

        double numOr(const Value& obj, const char* key, double fallback)
        {
            const Value* v = obj.find(key);
            return isNum(v) ? v->asDouble() : fallback;
        }

        bool isNear(double a, double b, double eps = 1e-9)
        { return std::fabs(a - b) <= eps; }

        const char* supportTypeName(SupportType t)
        { return t == SupportType::Fixed ? "Fixed" : "Roller"; }

        Value makeNumber(double v) { return Value::makeNumber(v); }
        Value makeString(const std::string& s) { return Value::makeString(s); }

        Value projectToValue(const Project& p, const Value& meta)
        {
            Value root = Value::makeObject();
            root.set("schema", makeString(BridgeModelIO::SCHEMA_ID));
            root.set("meta", meta);

            Value spans = Value::makeArray();
            for (double s : p.spans_m) spans.push_back(makeNumber(s));
            root.set("spans_m", spans);

            Value supports = Value::makeArray();
            for (const auto& s : p.supports)
            {
                Value item = Value::makeObject();
                item.set("x_m", makeNumber(s.x_m));
                item.set("type", makeString(supportTypeName(s.type)));
                supports.push_back(item);
            }
            root.set("supports", supports);

            root.set("n_elem_per_m", makeNumber(p.n_elem_per_m));

            Value material = Value::makeObject();
            material.set("E_GPa", makeNumber(p.material.E_GPa));
            material.set("rho_kg_m3", makeNumber(p.material.rho_kg_m3));
            material.set("allowStress_MPa", makeNumber(p.material.allowStress_MPa));
            root.set("material", material);

            Value section = Value::makeObject();
            if (p.section.type == SectionType::Rect)
            {
                section.set("type", makeString("Rect"));
                section.set("b_m", makeNumber(p.section.b_m));
                section.set("h_m", makeNumber(p.section.h_m));
            }
            else
            {
                section.set("type", makeString("Custom"));
                section.set("A_m2", makeNumber(p.section.A_m2));
                section.set("I_m4", makeNumber(p.section.I_m4));
                section.set("c_m", makeNumber(p.section.c_m));
            }
            root.set("section", section);

            root.set("g_m_s2", makeNumber(p.g_m_s2));
            root.set("allowDeflectionRatio", makeNumber(p.allowDeflectionRatio));

            Value basics = Value::makeArray();
            for (const auto& c : p.basicCases)
            {
                Value item = Value::makeObject();
                item.set("name", makeString(c.name));
                Value points = Value::makeArray();
                for (const auto& pt : c.point)
                {
                    Value v = Value::makeObject();
                    v.set("x_m", makeNumber(pt.x_m));
                    v.set("P_kN", makeNumber(pt.P_kN));
                    points.push_back(v);
                }
                item.set("point", points);
                Value udls = Value::makeArray();
                for (const auto& u : c.udl)
                {
                    Value v = Value::makeObject();
                    v.set("x1_m", makeNumber(u.x1_m));
                    v.set("x2_m", makeNumber(u.x2_m));
                    v.set("q_kN_per_m", makeNumber(u.q_kN_per_m));
                    udls.push_back(v);
                }
                item.set("udl", udls);
                item.set("selfWeight", Value::makeBool(c.selfWeight));
                basics.push_back(item);
            }
            root.set("basicCases", basics);

            Value combines = Value::makeArray();
            for (const auto& c : p.combineCases)
            {
                Value item = Value::makeObject();
                item.set("name", makeString(c.name));
                Value factors = Value::makeArray();
                for (const auto& f : c.factors)
                {
                    Value v = Value::makeObject();
                    v.set("caseName", makeString(f.caseName));
                    v.set("factor", makeNumber(f.factor));
                    factors.push_back(v);
                }
                item.set("factors", factors);
                combines.push_back(item);
            }
            root.set("combineCases", combines);
            return root;
        }

        // Canonical calculation fields only (schema / meta excluded).
        // Reuses projectToValue so serialization and version key can never diverge.
        Value canonicalValue(const Project& p)
        {
            Value root = projectToValue(p, Value::makeObject());
            root.asObject().erase("schema");
            root.asObject().erase("meta");
            return root;
        }

        void projectFromValue(const Value& root, Project& p)
        {
            p = Project();
            for (const auto& v : root.find("spans_m")->asArray()) p.spans_m.push_back(v.asDouble());
            for (const auto& v : root.find("supports")->asArray())
            {
                Support s;
                s.x_m = v.find("x_m")->asDouble();
                s.type = v.find("type")->asString() == "Fixed" ? SupportType::Fixed : SupportType::Roller;
                p.supports.push_back(s);
            }
            p.n_elem_per_m = root.find("n_elem_per_m")->asDouble();
            p.material.E_GPa = root.find("material")->find("E_GPa")->asDouble();
            p.material.rho_kg_m3 = numOr(*root.find("material"), "rho_kg_m3", 0.0);
            p.material.allowStress_MPa = numOr(*root.find("material"), "allowStress_MPa", 0.0);

            const Value& sec = *root.find("section");
            if (sec.find("type")->asString() == "Rect")
            {
                p.section.type = SectionType::Rect;
                p.section.b_m = sec.find("b_m")->asDouble();
                p.section.h_m = sec.find("h_m")->asDouble();
            }
            else
            {
                p.section.type = SectionType::Custom;
                p.section.A_m2 = sec.find("A_m2")->asDouble();
                p.section.I_m4 = sec.find("I_m4")->asDouble();
                p.section.c_m = sec.find("c_m")->asDouble();
            }
            p.hasSection = true;
            p.g_m_s2 = numOr(root, "g_m_s2", 9.81);
            p.allowDeflectionRatio = numOr(root, "allowDeflectionRatio", 0.0);

            if (const Value* basics = root.find("basicCases"))
            {
                for (const auto& v : basics->asArray())
                {
                    BasicLoadCase c;
                    c.name = v.find("name")->asString();
                    if (const Value* pts = v.find("point"))
                        for (const auto& pt : pts->asArray())
                            c.point.push_back(PointLoad{pt.find("x_m")->asDouble(), pt.find("P_kN")->asDouble()});
                    if (const Value* udls = v.find("udl"))
                        for (const auto& u : udls->asArray())
                            c.udl.push_back(UDL{u.find("x1_m")->asDouble(), u.find("x2_m")->asDouble(),
                                                u.find("q_kN_per_m")->asDouble()});
                    c.selfWeight = v.find("selfWeight") ? v.find("selfWeight")->asBool(false) : false;
                    p.basicCases.push_back(c);
                }
            }
            if (const Value* combines = root.find("combineCases"))
            {
                for (const auto& v : combines->asArray())
                {
                    CombineLoadCase c;
                    c.name = v.find("name")->asString();
                    if (const Value* factors = v.find("factors"))
                        for (const auto& f : factors->asArray())
                            c.factors.push_back(CombineFactor{f.find("caseName")->asString(),
                                                             f.find("factor")->asDouble()});
                    p.combineCases.push_back(c);
                }
            }
        }

        std::string readAllText(const std::string& path)
        {
            std::ifstream in(path, std::ios::binary);
            if (!in) return std::string();
            std::ostringstream ss;
            ss << in.rdbuf();
            return ss.str();
        }

#ifdef _WIN32
        std::wstring utf8ToWide(const std::string& s)
        {
            const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
            if (n <= 0) return std::wstring();
            std::wstring w(static_cast<std::size_t>(n), L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
            w.resize(static_cast<std::size_t>(n - 1));
            return w;
        }
        bool replaceFile(const std::string& tmp, const std::string& dst)
        {
            return MoveFileExW(utf8ToWide(tmp).c_str(), utf8ToWide(dst).c_str(),
                               MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
        }
#else
        bool replaceFile(const std::string& tmp, const std::string& dst)
        { return std::rename(tmp.c_str(), dst.c_str()) == 0; }
#endif
    }

    std::string IoIssue::codeName() const
    {
        switch (code)
        {
        case ErrorCode::Ok: return "Ok";
        case ErrorCode::E001_ModelIncomplete: return "E001";
        case ErrorCode::E002_InvalidParameter: return "E002";
        case ErrorCode::E003_InvalidLoad: return "E003";
        case ErrorCode::E004_Unconstrained: return "E004";
        case ErrorCode::E005_SolveFailed: return "E005";
        case ErrorCode::E006_BadFile: return "E006";
        case ErrorCode::E007_StaleResult: return "E007";
        }
        return "E???";
    }

    std::string IoIssue::toString() const
    {
        return codeName() + (field.empty() ? "" : " [" + field + "]") + " " + message;
    }

    std::string IoResult::firstMessage() const
    { return issues.empty() ? std::string() : issues.front().toString(); }

    const char* BridgeModelIO::SCHEMA_ID = "BridgeCAE/1.0";

    IoResult BridgeModelIO::validateText(const std::string& text,
                                         std::vector<std::string>* warnings)
    {
        std::string parseError;
        const Value root = Value::parse(text, parseError);
        if (!parseError.empty())
            return oneIssue(ErrorCode::E006_BadFile, "$", "invalid JSON: " + parseError);
        return validate(root, warnings);
    }

    IoResult BridgeModelIO::validate(const Value& root, std::vector<std::string>* warnings)
    {
        IoResult res;
        const std::vector<const char*> rootKeys = {
            "schema", "meta", "spans_m", "supports", "n_elem_per_m", "material",
            "section", "g_m_s2", "allowDeflectionRatio", "basicCases", "combineCases"
        };
        const std::vector<const char*> materialKeys = {"E_GPa", "rho_kg_m3", "allowStress_MPa"};
        const std::vector<const char*> rectKeys = {"type", "b_m", "h_m"};
        const std::vector<const char*> customKeys = {"type", "A_m2", "I_m4", "c_m"};
        const std::vector<const char*> supportKeys = {"x_m", "type"};
        const std::vector<const char*> basicKeys = {"name", "point", "udl", "selfWeight"};
        const std::vector<const char*> pointKeys = {"x_m", "P_kN"};
        const std::vector<const char*> udlKeys = {"x1_m", "x2_m", "q_kN_per_m"};
        const std::vector<const char*> combineKeys = {"name", "factors"};
        const std::vector<const char*> factorKeys = {"caseName", "factor"};

        // Version first: reject unknown schema without guessing (matches tools/check_bridge_json.py).
        if (!root.isObject())
            return oneIssue(ErrorCode::E006_BadFile, "$", "root must be a JSON object");
        const Value* schema = root.find("schema");
        if (schema == nullptr || !schema->isString() || schema->asString() != SCHEMA_ID)
            return oneIssue(ErrorCode::E006_BadFile, "schema",
                            "expected '" + std::string(SCHEMA_ID) + "', got '" +
                            (schema ? schema->asString() : "<missing>") + "'");
        checkAllowedKeys(root, rootKeys, "", res);
        if (const Value* meta = root.find("meta"))
            if (!meta->isObject())
                addIssue(res, ErrorCode::E006_BadFile, "meta", "meta must be a JSON object");

        // spans_m -> total length L
        double L = 0.0;
        const Value* spansV = root.find("spans_m");
        if (spansV == nullptr || !spansV->isArray() || spansV->asArray().empty())
            addIssue(res, ErrorCode::E001_ModelIncomplete, "spans_m", "missing or empty spans list");
        else
        {
            for (std::size_t i = 0; i < spansV->asArray().size(); ++i)
            {
                const Value* v = &spansV->asArray()[i];
                if (!isNum(v) || v->asDouble() <= 0.0)
                    addIssue(res, ErrorCode::E002_InvalidParameter,
                             "spans_m[" + std::to_string(i) + "]", "span must be a finite positive number");
                else L += v->asDouble();
            }
        }
        const bool spansOk = res.ok();

        double dummy = 0.0;
        readNumber(root, "n_elem_per_m", "", dummy, res, true, 0.0, true, false, 1e6);
        readNumber(root, "g_m_s2", "", dummy, res, false, 9.81, true);
        readNumber(root, "allowDeflectionRatio", "", dummy, res, false, 0.0, false, true);

        // supports
        int fixedCount = 0;
        std::set<long long> supportX;
        const Value* supportsV = root.find("supports");
        if (supportsV == nullptr || !supportsV->isArray() || supportsV->asArray().empty())
            addIssue(res, ErrorCode::E001_ModelIncomplete, "supports", "at least one support is required");
        else
        {
            for (std::size_t i = 0; i < supportsV->asArray().size(); ++i)
            {
                const std::string path = "supports[" + std::to_string(i) + "]";
                const Value& s = supportsV->asArray()[i];
                if (!s.isObject()) { addIssue(res, ErrorCode::E001_ModelIncomplete, path, "support must be an object"); continue; }
                checkAllowedKeys(s, supportKeys, path, res);
                const Value* xv = s.find("x_m");
                const Value* tv = s.find("type");
                if (!isNum(xv))
                    addIssue(res, ErrorCode::E003_InvalidLoad, path + ".x_m", "support position must be finite");
                else
                {
                    const double x = xv->asDouble();
                    if (spansOk && (x < -1e-9 || x > L + 1e-9))
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".x_m", "support position out of [0, L]");
                    else
                        supportX.insert(static_cast<long long>(std::llround(x * 1e9)));
                }
                if (tv == nullptr || !tv->isString() ||
                    (tv->asString() != "Roller" && tv->asString() != "Fixed"))
                    addIssue(res, ErrorCode::E002_InvalidParameter, path + ".type", "expected Roller or Fixed");
                else if (tv->asString() == "Fixed") ++fixedCount;
            }
            if (supportX.size() != supportsV->asArray().size() && res.ok())
                addIssue(res, ErrorCode::E002_InvalidParameter, "supports", "duplicate support location");
            if (res.ok() && supportsV->asArray().size() < 2 && fixedCount == 0)
                addIssue(res, ErrorCode::E004_Unconstrained, "supports",
                         "single Roller support without a Fixed end leaves vertical rigid-body motion");
        }

        // material
        double rho = 0.0;
        const Value* matV = root.find("material");
        if (matV == nullptr || !matV->isObject())
            addIssue(res, ErrorCode::E001_ModelIncomplete, "material", "missing material object");
        else
        {
            checkAllowedKeys(*matV, materialKeys, "material", res);
            readNumber(*matV, "E_GPa", "material", dummy, res, true, 0.0, true);
            readNumber(*matV, "rho_kg_m3", "material", rho, res, false, 0.0, false, true);
            readNumber(*matV, "allowStress_MPa", "material", dummy, res, false, 0.0, false, true);
        }

        // section
        const Value* secV = root.find("section");
        if (secV == nullptr || !secV->isObject())
            addIssue(res, ErrorCode::E001_ModelIncomplete, "section", "missing section object");
        else
        {
            const Value* st = secV->find("type");
            if (st == nullptr || !st->isString() ||
                (st->asString() != "Rect" && st->asString() != "Custom"))
                addIssue(res, ErrorCode::E002_InvalidParameter, "section.type", "expected Rect or Custom");
            else if (st->asString() == "Rect")
            {
                checkAllowedKeys(*secV, rectKeys, "section", res);
                readNumber(*secV, "b_m", "section", dummy, res, true, 0.0, true);
                readNumber(*secV, "h_m", "section", dummy, res, true, 0.0, true);
            }
            else
            {
                checkAllowedKeys(*secV, customKeys, "section", res);
                readNumber(*secV, "A_m2", "section", dummy, res, true, 0.0, true);
                readNumber(*secV, "I_m4", "section", dummy, res, true, 0.0, true);
                readNumber(*secV, "c_m", "section", dummy, res, true, 0.0, true);
            }
        }

        // basicCases
        std::set<std::string> basicNames, allNames;
        const Value* basicsV = root.find("basicCases");
        if (basicsV == nullptr || !basicsV->isArray() || basicsV->asArray().empty())
            addIssue(res, ErrorCode::E001_ModelIncomplete, "basicCases", "at least one basic load case is required");
        else
        {
            for (std::size_t i = 0; i < basicsV->asArray().size(); ++i)
            {
                const std::string path = "basicCases[" + std::to_string(i) + "]";
                const Value& c = basicsV->asArray()[i];
                if (!c.isObject()) { addIssue(res, ErrorCode::E001_ModelIncomplete, path, "case must be an object"); continue; }
                checkAllowedKeys(c, basicKeys, path, res);
                const Value* nv = c.find("name");
                if (nv == nullptr || !nv->isString() || nv->asString().empty())
                    addIssue(res, ErrorCode::E001_ModelIncomplete, path + ".name", "case name must be non-empty");
                else if (!allNames.insert(nv->asString()).second)
                    addIssue(res, ErrorCode::E002_InvalidParameter, path + ".name", "duplicate load case name");
                else basicNames.insert(nv->asString());

                if (const Value* pts = c.find("point"))
                {
                    if (!pts->isArray())
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".point", "point must be an array");
                    else
                        for (std::size_t j = 0; j < pts->asArray().size(); ++j)
                        {
                            const std::string fp = path + ".point[" + std::to_string(j) + "]";
                            const Value& pt = pts->asArray()[j];
                            if (!pt.isObject()) { addIssue(res, ErrorCode::E003_InvalidLoad, fp, "must be an object"); continue; }
                            checkAllowedKeys(pt, pointKeys, fp, res);
                            const Value* xv = pt.find("x_m");
                            if (!isNum(xv))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".x_m", "position must be finite");
                            else if (spansOk && (xv->asDouble() < -1e-9 || xv->asDouble() > L + 1e-9))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".x_m", "position out of [0, L]");
                            if (!isNum(pt.find("P_kN")))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".P_kN", "force must be finite");
                        }
                }
                if (const Value* udls = c.find("udl"))
                {
                    if (!udls->isArray())
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".udl", "udl must be an array");
                    else
                        for (std::size_t j = 0; j < udls->asArray().size(); ++j)
                        {
                            const std::string fp = path + ".udl[" + std::to_string(j) + "]";
                            const Value& u = udls->asArray()[j];
                            if (!u.isObject()) { addIssue(res, ErrorCode::E003_InvalidLoad, fp, "must be an object"); continue; }
                            checkAllowedKeys(u, udlKeys, fp, res);
                            const Value* x1 = u.find("x1_m");
                            const Value* x2 = u.find("x2_m");
                            if (!isNum(x1) || !isNum(x2))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp, "interval endpoints must be finite");
                            else
                            {
                                if (spansOk && (x1->asDouble() < -1e-9 || x2->asDouble() > L + 1e-9))
                                    addIssue(res, ErrorCode::E003_InvalidLoad, fp, "interval out of [0, L]");
                                if (!(x1->asDouble() < x2->asDouble()))
                                    addIssue(res, ErrorCode::E003_InvalidLoad, fp, "require x1_m < x2_m");
                            }
                            if (!isNum(u.find("q_kN_per_m")))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".q_kN_per_m", "q must be finite");
                        }
                }
                if (const Value* sw = c.find("selfWeight"))
                {
                    if (!sw->isBool())
                        addIssue(res, ErrorCode::E002_InvalidParameter, path + ".selfWeight", "must be boolean");
                    else if (sw->asBool() && isNear(rho, 0.0) && warnings)
                        warnings->push_back("case '" + (nv ? nv->asString() : std::string()) +
                                            "' enables selfWeight but rho=0, contribution is zero");
                }
            }
        }

        // combineCases
        if (const Value* combines = root.find("combineCases"))
        {
            if (!combines->isArray())
                addIssue(res, ErrorCode::E003_InvalidLoad, "combineCases", "must be an array");
            else
                for (std::size_t i = 0; i < combines->asArray().size(); ++i)
                {
                    const std::string path = "combineCases[" + std::to_string(i) + "]";
                    const Value& c = combines->asArray()[i];
                    if (!c.isObject()) { addIssue(res, ErrorCode::E003_InvalidLoad, path, "must be an object"); continue; }
                    checkAllowedKeys(c, combineKeys, path, res);
                    const Value* nv = c.find("name");
                    if (nv == nullptr || !nv->isString() || nv->asString().empty())
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".name", "case name must be non-empty");
                    else if (!allNames.insert(nv->asString()).second)
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".name", "duplicate load case name");

                    const Value* fs = c.find("factors");
                    if (fs == nullptr || !fs->isArray() || fs->asArray().empty())
                        addIssue(res, ErrorCode::E003_InvalidLoad, path + ".factors",
                                 "combination requires at least one factor");
                    else
                        for (std::size_t j = 0; j < fs->asArray().size(); ++j)
                        {
                            const std::string fp = path + ".factors[" + std::to_string(j) + "]";
                            const Value& f = fs->asArray()[j];
                            if (!f.isObject()) { addIssue(res, ErrorCode::E003_InvalidLoad, fp, "must be an object"); continue; }
                            checkAllowedKeys(f, factorKeys, fp, res);
                            const Value* ref = f.find("caseName");
                            if (ref == nullptr || !ref->isString() || basicNames.find(ref->asString()) == basicNames.end())
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".caseName",
                                         "reference must be an existing basic load case");
                            if (!isNum(f.find("factor")))
                                addIssue(res, ErrorCode::E003_InvalidLoad, fp + ".factor", "factor must be finite");
                        }
                }
        }
        return res;
    }

    IoResult BridgeModelIO::readFile(const std::string& path, Project& out,
                                     std::string* metaJson, std::vector<std::string>* warnings)
    {
        const std::string text = readAllText(path);
        if (text.empty())
            return oneIssue(ErrorCode::E006_BadFile, path, "cannot read file or file is empty");
        const IoResult vr = validateText(text, warnings);
        if (!vr.ok()) return vr;
        std::string parseError;
        const Value root = Value::parse(text, parseError);
        if (!parseError.empty())
            return oneIssue(ErrorCode::E006_BadFile, path, "invalid JSON: " + parseError);
        Project temp;
        projectFromValue(root, temp);
        out = std::move(temp);
        if (metaJson)
        {
            const Value* meta = root.find("meta");
            *metaJson = meta ? meta->dump(2) : std::string("{}");
        }
        return IoResult();
    }

    std::string BridgeModelIO::toJson(const Project& project, const std::string& metaJson)
    {
        Value meta = Value::makeObject();
        if (!metaJson.empty())
        {
            std::string err;
            const Value parsed = Value::parse(metaJson, err);
            if (err.empty() && parsed.isObject()) meta = parsed;
        }
        return projectToValue(project, meta).dump(2) + "\n";
    }

    IoResult BridgeModelIO::writeFile(const std::string& path, const Project& project,
                                      const std::string& metaJson)
    {
        const std::string text = toJson(project, metaJson);
        const IoResult vr = validateText(text);
        if (!vr.ok()) return vr;

        const std::string tmp = path + ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (!out) return oneIssue(ErrorCode::E006_BadFile, path, "cannot create temporary file for writing");
            out.write(text.data(), static_cast<std::streamsize>(text.size()));
            out.flush();
            if (!out.good())
            {
                out.close();
                std::remove(tmp.c_str());
                return oneIssue(ErrorCode::E006_BadFile, path, "failed while writing temporary file");
            }
        }
        if (!replaceFile(tmp, path))
        {
            std::remove(tmp.c_str());
            return oneIssue(ErrorCode::E006_BadFile, path, "cannot replace target file (check path/permission)");
        }
        return IoResult();
    }

    std::string BridgeModelIO::canonicalModel(const Project& project)
    { return canonicalValue(project).dump(-1); }

    std::string BridgeModelIO::modelVersion(const Project& project)
    { return Sha256::hex(canonicalModel(project)); }

    std::string BridgeModelIO::caseKey(const Project& project, const std::string& caseName)
    { return Sha256::hex(modelVersion(project) + "|" + caseName); }

    bool BridgeModelIO::equals(const Project& a, const Project& b)
    { return canonicalModel(a) == canonicalModel(b); }
}
