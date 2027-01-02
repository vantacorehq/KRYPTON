#include "krypton/analyzer.hpp"
#include <set>
#include <sstream>

namespace krypton {
namespace {
std::string quote(const std::string& value) {
    std::ostringstream out;
    out << '"';
    constexpr char hex[] = "0123456789abcdef";
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20) out << "\\u00" << hex[c >> 4] << hex[c & 0x0f];
            else out << static_cast<char>(c);
        }
    }
    out << '"';
    return out.str();
}
const char* level(Severity severity) {
    switch (severity) {
    case Severity::critical:
    case Severity::high: return "error";
    case Severity::medium: return "warning";
    case Severity::low:
    case Severity::info: return "note";
    }
    return "warning";
}
}
std::string to_sarif(const Report& report) {
    std::set<std::string> rules;
    for (const auto& finding : report.findings) rules.insert(finding.code);
    std::ostringstream out;
    out << "{\n"
        << "  \"$schema\": \"https://json.schemastore.org/sarif-2.1.0.json\",\n"
        << "  \"version\": \"2.1.0\",\n"
        << "  \"runs\": [{\n"
        << "    \"tool\": {\"driver\": {\"name\": \"KRYPTON\", \"version\": \"1.0.0\", \"rules\": [";
    bool first = true;
    for (const auto& rule : rules) {
        if (!first) out << ',';
        first = false;
        out << "{\"id\":" << quote(rule) << ",\"shortDescription\":{\"text\":" << quote(rule) << "}}";
    }
    out << "] }},\n    \"invocations\": [{\"executionSuccessful\": "
        << (report.errors.empty() ? "true" : "false") << "}],\n"
        << "    \"results\": [";
    for (std::size_t i = 0; i < report.findings.size(); ++i) {
        const auto& finding = report.findings[i];
        if (i) out << ',';
        out << "{\"ruleId\":" << quote(finding.code)
            << ",\"level\":" << quote(level(finding.severity))
            << ",\"message\":{\"text\":" << quote(finding.message) << "}";
        if (!finding.address.empty()) {
            out << ",\"locations\":[{\"logicalLocations\":[{\"name\":"
                << quote(finding.address) << ",\"kind\":\"resource\"}]}]";
        }
        out << ",\"properties\":{\"action\":" << quote(finding.action)
            << ",\"score\":" << finding.score
            << ",\"severity\":" << quote(severity_name(finding.severity)) << "}}";
    }
    out << "]\n  }]\n}\n";
    return out.str();
}
}
