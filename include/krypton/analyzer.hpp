#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
namespace krypton {
enum class Severity { info, low, medium, high, critical };
struct Finding { std::string address, action, code, message; Severity severity; int score; };
struct Resource { std::string address, type, name, action; std::vector<std::string> dependencies, changed_paths, blast_radius; int score{}; };
struct Report { std::string format_version{"1"}; int total_score{}; Severity overall{Severity::info}; std::size_t creates{},updates{},replacements{},deletes{},reads{},noops{},forgets{}; std::vector<Resource> resources; std::vector<Finding> findings; std::vector<std::string> errors; };
struct Options { int fail_on_score{60}; bool strict_unknown_actions{true}; };
Report analyze(std::string_view input, const Options& options = {});
std::string to_json(const Report& report);
std::string to_text(const Report& report);
std::string to_sarif(const Report& report);
std::string severity_name(Severity severity);
}
