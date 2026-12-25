// BridgeCAE .bridge.json project IO (integration role: Ding Jianjie).
// Uses Bridge::Project / Bridge::ErrorCode from bridge-core/src/solver/BridgeTypes.h
// directly; no second data model, no Qt and no third-party JSON dependency.
//
// Units in the file are engineering input units (m, GPa, kg/m^3, kN, kN/m, MPa),
// identical to Bridge::Project; SI conversion happens inside BeamSolver only.
#ifndef BRIDGE_PROJECT_IO_BRIDGEMODELIO_H
#define BRIDGE_PROJECT_IO_BRIDGEMODELIO_H

#include "BridgeTypes.h"
#include "Json.h"

#include <string>
#include <vector>

namespace Bridge
{
    struct IoIssue
    {
        ErrorCode code = ErrorCode::Ok;
        std::string field;   // JSON path, e.g. "basicCases[0].udl[0]"
        std::string message;

        std::string codeName() const;
        std::string toString() const;
    };

    struct IoResult
    {
        std::vector<IoIssue> issues;
        bool ok() const { return issues.empty(); }
        std::string firstMessage() const;
    };

    class BridgeModelIO
    {
    public:
        static const char* SCHEMA_ID;  // "BridgeCAE/1.0"

        // Read and validate a .bridge.json file into a temporary Project.
        // On failure `out` is untouched (caller keeps the current project).
        // `metaJson`, if non-null, receives the preserved meta object as JSON text.
        static IoResult readFile(const std::string& path, Project& out,
                                 std::string* metaJson = nullptr,
                                 std::vector<std::string>* warnings = nullptr);

        // Validate and atomically write a Project to path, preserving meta.
        // On failure the existing file on disk is left unchanged.
        static IoResult writeFile(const std::string& path, const Project& project,
                                  const std::string& metaJson = "{}");

        // Validate an in-memory JSON text (same rules as readFile).
        static IoResult validateText(const std::string& text,
                                     std::vector<std::string>* warnings = nullptr);

        // Validate a parsed JSON object.
        static IoResult validate(const Json::Value& root,
                                 std::vector<std::string>* warnings = nullptr);

        // Serialize a Project to UTF-8 .bridge.json text (with schema and meta).
        static std::string toJson(const Project& project,
                                  const std::string& metaJson = "{}");

        // Deterministic canonical JSON of calculation fields (excludes schema/meta),
        // with shortest round-trip numbers and sorted keys; identical in Python tool.
        static std::string canonicalModel(const Project& project);

        // SHA-256 hex of canonicalModel / (modelVersion + "|" + caseName).
        // Used by the integration layer to invalidate stale results (E007).
        static std::string modelVersion(const Project& project);
        static std::string caseKey(const Project& project, const std::string& caseName);

        // Field-by-field comparison of serialized model fields (roundtrip check).
        static bool equals(const Project& a, const Project& b);
    };
}
#endif
