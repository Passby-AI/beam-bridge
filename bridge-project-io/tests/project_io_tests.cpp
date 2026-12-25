// Console self-tests for BridgeModelIO (no GoogleTest dependency).
// Run: project_io_tests [optional path to models/ directory]
#include "BridgeModelIO.h"
#include "Sha256.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    int g_passed = 0;
    int g_failed = 0;

    void check(bool cond, const std::string& name, const std::string& detail = "")
    {
        if (cond)
        {
            ++g_passed;
            std::cout << "[PASS] " << name << "\n";
        }
        else
        {
            ++g_failed;
            std::cout << "[FAIL] " << name << (detail.empty() ? "" : " : " + detail) << "\n";
        }
    }

    const char* V001 = R"json({
  "schema": "BridgeCAE/1.0",
  "meta": {"caseId": "V-001", "title": "simply supported UDL"},
  "spans_m": [10.0],
  "supports": [
    {"x_m": 0.0, "type": "Roller"},
    {"x_m": 10.0, "type": "Roller"}
  ],
  "n_elem_per_m": 1.0,
  "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0, "allowStress_MPa": 0.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81,
  "allowDeflectionRatio": 0.0,
  "basicCases": [
    {"name": "Q", "point": [],
     "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}],
     "selfWeight": false}
  ],
  "combineCases": []
})json";

    const char* V005 = R"json({
  "schema": "BridgeCAE/1.0",
  "meta": {"caseId": "V-005"},
  "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}, {"x_m": 10.0, "type": "Roller"}],
  "n_elem_per_m": 1.0,
  "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0, "allowStress_MPa": 15.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81,
  "allowDeflectionRatio": 400.0,
  "basicCases": [
    {"name": "Q", "point": [], "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}], "selfWeight": false},
    {"name": "P", "point": [{"x_m": 5.0, "P_kN": 100.0}], "udl": [], "selfWeight": false},
    {"name": "G", "point": [], "udl": [], "selfWeight": true}
  ],
  "combineCases": [
    {"name": "C1", "factors": [{"caseName": "G", "factor": 1.2}, {"caseName": "Q", "factor": 1.4}]},
    {"name": "C2", "factors": [{"caseName": "Q", "factor": 1.0}, {"caseName": "P", "factor": -0.5}]},
    {"name": "C3", "factors": [{"caseName": "Q", "factor": 0.0}]}
  ]
})json";

    const char* BAD_E001 = R"json({
  "schema": "BridgeCAE/1.0", "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}, {"x_m": 10.0, "type": "Roller"}],
  "n_elem_per_m": 1.0, "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0},
  "g_m_s2": 9.81, "allowDeflectionRatio": 0.0,
  "basicCases": [{"name": "Q", "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}]}],
  "combineCases": []
})json";

    const char* BAD_E002 = R"json({
  "schema": "BridgeCAE/1.0", "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}, {"x_m": 10.0, "type": "Roller"}],
  "n_elem_per_m": 1.0, "material": {"E_GPa": 0.0, "rho_kg_m3": 2500.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81, "allowDeflectionRatio": 0.0,
  "basicCases": [{"name": "Q", "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}]}],
  "combineCases": []
})json";

    const char* BAD_E003 = R"json({
  "schema": "BridgeCAE/1.0", "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}, {"x_m": 10.0, "type": "Roller"}],
  "n_elem_per_m": 1.0, "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81, "allowDeflectionRatio": 0.0,
  "basicCases": [{"name": "Q", "udl": [{"x1_m": 0.0, "x2_m": 15.0, "q_kN_per_m": 20.0}]}],
  "combineCases": []
})json";

    const char* BAD_E004 = R"json({
  "schema": "BridgeCAE/1.0", "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}],
  "n_elem_per_m": 1.0, "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81, "allowDeflectionRatio": 0.0,
  "basicCases": [{"name": "Q", "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}]}],
  "combineCases": []
})json";

    const char* BAD_E006 = R"json({
  "schema": "BridgeCAE/0.9", "spans_m": [10.0],
  "supports": [{"x_m": 0.0, "type": "Roller"}, {"x_m": 10.0, "type": "Roller"}],
  "n_elem_per_m": 1.0, "material": {"E_GPa": 30.0, "rho_kg_m3": 2500.0},
  "section": {"type": "Rect", "b_m": 0.3, "h_m": 0.6},
  "g_m_s2": 9.81, "allowDeflectionRatio": 0.0,
  "basicCases": [{"name": "Q", "udl": [{"x1_m": 0.0, "x2_m": 10.0, "q_kN_per_m": 20.0}]}],
  "combineCases": []
})json";

    std::string codeOf(const Bridge::IoResult& r)
    { return r.ok() ? "Ok" : r.issues.front().codeName(); }

    void testInvalidCases()
    {
        struct Case { const char* name; const char* text; const char* expected; };
        const Case cases[] = {
            {"BAD-E001_missing_section", BAD_E001, "E001"},
            {"BAD-E002_zero_modulus", BAD_E002, "E002"},
            {"BAD-E003_udl_out_of_range", BAD_E003, "E003"},
            {"BAD-E004_unconstrained", BAD_E004, "E004"},
            {"BAD-E006_schema_version", BAD_E006, "E006"},
            {"trailing comma", "{\"schema\":\"BridgeCAE/1.0\",}", "E006"},
            {"NaN literal", "{\"schema\":\"BridgeCAE/1.0\",\"spans_m\":[NaN]}", "E006"},
            {"bad UTF-8", "{\"schema\":\"\xff\"}", "E006"},
        };
        for (const auto& c : cases)
        {
            const Bridge::IoResult r = Bridge::BridgeModelIO::validateText(c.text);
            check(codeOf(r) == c.expected, std::string("reject ") + c.name,
                  "expected " + std::string(c.expected) + ", got " + codeOf(r));
        }
    }

    void testRoundtripAndVersion()
    {
        const std::string tmp = "project_io_selftest_tmp.bridge.json";
        const std::string tmp2 = "project_io_selftest_tmp2.bridge.json";
        std::remove(tmp.c_str());
        std::remove(tmp2.c_str());

        Bridge::Project p;
        std::string meta, w;
        std::vector<std::string> warnings;
        {
            std::ofstream f(tmp, std::ios::binary);
            f << V001;
        }
        Bridge::IoResult r = Bridge::BridgeModelIO::readFile(tmp, p, &meta, &warnings);
        check(r.ok(), "read V-001", r.firstMessage());
        check(p.spans_m.size() == 1 && p.spans_m[0] == 10.0 && p.material.E_GPa == 30.0,
              "V-001 fields mapped to Bridge::Project");
        check(p.basicCases.size() == 1 && p.basicCases[0].name == "Q" &&
              p.basicCases[0].udl.size() == 1 && p.basicCases[0].udl[0].q_kN_per_m == 20.0,
              "V-001 load case mapped");
        check(meta.find("V-001") != std::string::npos, "meta preserved on read");

        const std::string v1 = Bridge::BridgeModelIO::modelVersion(p);
        const std::string k1 = Bridge::BridgeModelIO::caseKey(p, "Q");
        check(v1.size() == 64 && k1.size() == 64, "version/case key are SHA-256 hex");

        r = Bridge::BridgeModelIO::writeFile(tmp2, p, meta);
        check(r.ok(), "write V-001", r.firstMessage());

        Bridge::Project p2;
        std::string meta2;
        r = Bridge::BridgeModelIO::readFile(tmp2, p2, &meta2);
        check(r.ok() && Bridge::BridgeModelIO::equals(p, p2) && meta2 == meta,
              "save-reopen roundtrip keeps model and meta", r.firstMessage());
        check(Bridge::BridgeModelIO::modelVersion(p2) == v1, "version key stable after roundtrip");

        // meta-only change must not change version; model change must.
        Bridge::Project p3 = p;
        p3.material.E_GPa = 31.0;
        check(Bridge::BridgeModelIO::modelVersion(p3) != v1, "model change invalidates version");
        check(Bridge::BridgeModelIO::caseKey(p, "P") != k1, "case change invalidates caseKey");

        // Invalid project must never overwrite an existing file (atomic protection).
        std::ifstream before(tmp2, std::ios::binary);
        std::ostringstream ss; ss << before.rdbuf(); before.close();
        Bridge::Project bad = p;
        bad.material.E_GPa = 0.0;
        r = Bridge::BridgeModelIO::writeFile(tmp2, bad, meta);
        check(codeOf(r) == "E002", "write rejects invalid project with E002", codeOf(r));
        std::ifstream after(tmp2, std::ios::binary);
        std::ostringstream ss2; ss2 << after.rdbuf(); after.close();
        check(ss.str() == ss2.str(), "failed save preserves original file");

        // Combination / selfWeight & rho=0 warning
        std::ofstream f2(tmp, std::ios::binary);
        f2 << V005;
        f2.close();
        warnings.clear();
        r = Bridge::BridgeModelIO::readFile(tmp, p, &meta, &warnings);
        check(r.ok() && p.basicCases.size() == 3 && p.combineCases.size() == 3, "V-005 combinations loaded");
        check(p.combineCases[0].factors[0].caseName == "G" && p.combineCases[0].factors[0].factor == 1.2,
              "combination caseName/factor mapped");

        std::string zeroRho = std::string(V005);
        const std::size_t pos = zeroRho.find("\"rho_kg_m3\": 2500.0");
        if (pos != std::string::npos) zeroRho.replace(pos, 19, "\"rho_kg_m3\": 0.0");
        r = Bridge::BridgeModelIO::validateText(zeroRho, &warnings);
        check(r.ok() && !warnings.empty(), "selfWeight with rho=0 produces warning");

        std::remove(tmp.c_str());
        std::remove(tmp2.c_str());
    }

    void testJsonParserAndSha256()
    {
        check(Bridge::Sha256::hex("abc") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "SHA-256 known vector (abc)");
        check(Bridge::Sha256::hex("") ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "SHA-256 known vector (empty)");

        std::string err;
        Bridge::Json::Value v = Bridge::Json::Value::parse("{\"b\":2,\"a\":[1,true,null,\"\\u4e2d\"]}", err);
        check(err.empty() && v.isObject() && v.find("a")->asArray().size() == 4, "JSON parse object/array");
        check(v.dump(-1) == "{\"a\":[1,true,null,\"\xe4\xb8\xad\"],\"b\":2}", "canonical sorted compact dump");
        v = Bridge::Json::Value::parse("{\"schema\":\"BridgeCAE/1.0\",\"unknown\":1}", err);
        check(err.empty() && !Bridge::BridgeModelIO::validate(v).ok(), "unknown field rejected with E006");
    }

    void testModelFile(const std::string& path, const std::string& expectedCode)
    {
        const std::string tmp = "project_io_roundtrip_tmp.bridge.json";
        Bridge::Project p;
        std::string meta;
        Bridge::IoResult r = Bridge::BridgeModelIO::readFile(path, p, &meta);
        if (!expectedCode.empty())
        {
            check(codeOf(r) == expectedCode, "models/" + path + " rejects " + expectedCode, codeOf(r));
            return;
        }
        check(r.ok(), "models/ read " + path, r.firstMessage());
        if (!r.ok()) return;
        r = Bridge::BridgeModelIO::writeFile(tmp, p, meta);
        Bridge::Project p2;
        Bridge::IoResult r2 = Bridge::BridgeModelIO::readFile(tmp, p2);
        check(r.ok() && r2.ok() && Bridge::BridgeModelIO::equals(p, p2), "models/ roundtrip " + path);
        std::remove(tmp.c_str());
    }
}

int main(int argc, char** argv)
{
    testJsonParserAndSha256();
    testInvalidCases();
    testRoundtripAndVersion();
    if (argc > 1)
    {
        const std::string dir = argv[1];
        std::ifstream probe(dir + "/V-001_simply_supported_udl.bridge.json");
        if (probe.good())
        {
            probe.close();
            testModelFile(dir + "/V-001_simply_supported_udl.bridge.json", "");
            testModelFile(dir + "/V-002_simply_supported_midpoint.bridge.json", "");
            testModelFile(dir + "/V-003_cantilever_tip.bridge.json", "");
            testModelFile(dir + "/V-004_continuous2span_udl.bridge.json", "");
            testModelFile(dir + "/V-005_combination_limits.bridge.json", "");
            testModelFile(dir + "/invalid/BAD-E001_missing_section.bridge.json", "E001");
            testModelFile(dir + "/invalid/BAD-E002_zero_modulus.bridge.json", "E002");
            testModelFile(dir + "/invalid/BAD-E003_udl_out_of_range.bridge.json", "E003");
            testModelFile(dir + "/invalid/BAD-E004_unconstrained.bridge.json", "E004");
            testModelFile(dir + "/invalid/BAD-E006_schema_version.bridge.json", "E006");
        }
    }
    std::cout << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
