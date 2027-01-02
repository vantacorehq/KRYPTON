#include "krypton/analyzer.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        if (!ok) { std::cerr << "FAIL " << name << '\n'; ++failures; }
    };
    auto plan = [](const std::string& actions, const std::string& address = "aws_instance.web") {
        return R"({"resource_changes":[{"address":")" + address +
            R"(","type":"aws_instance","name":"web","change":{"actions":)" + actions +
            R"(},"depends_on":["aws_vpc.main","aws_vpc.main"]}]})";
    };

    auto create = krypton::analyze(plan(R"(["create"])"));
    check(create.creates == 1 && create.total_score == 2, "create");
    check(create.resources[0].dependencies.size() == 1, "dependency deduplication");
    auto update = krypton::analyze(plan(R"(["update"])"));
    check(update.updates == 1 && update.total_score == 10, "update");
    auto deletion = krypton::analyze(plan(R"(["delete"])"));
    check(deletion.deletes == 1 && deletion.total_score == 60, "delete");
    auto replacement = krypton::analyze(plan(R"(["delete","create"])"));
    check(replacement.replacements == 1 && replacement.total_score == 45, "replacement");
    auto noop = krypton::analyze(plan(R"(["no-op"])"));
    check(noop.noops == 1 && noop.total_score == 0, "no-op");
    check(!krypton::analyze("{bad}").errors.empty(), "invalid JSON");
    check(!krypton::analyze("{}").errors.empty(), "missing resource_changes");
    check(krypton::analyze(plan(R"(["create"])") + " \n").errors.empty(), "trailing whitespace");
    check(!krypton::analyze(plan(R"(["unknown"])")).errors.empty(), "unknown action");
    check(krypton::analyze(R"({"resource_changes":[{"address":"x","change":{"actions":["create"]}},{"address":"x","change":{"actions":["delete"]}}]})").errors.size() == 1, "duplicate address");

    krypton::Options threshold;
    threshold.fail_on_score = 10;
    auto threshold_report = krypton::analyze(plan(R"(["update"])"), threshold);
    check(threshold_report.findings.back().code == "PLAN_THRESHOLD", "threshold");

    const std::string graph = R"({"resource_changes":[
      {"address":"vpc","change":{"actions":["update"],"before":{"cidr":"10.0.0.0/16"},"after":{"cidr":"10.1.0.0/16"}}},
      {"address":"subnet","depends_on":["vpc"],"change":{"actions":["no-op"]}},
      {"address":"vm","depends_on":["subnet"],"change":{"actions":["no-op"]}}
    ]})";
    auto impact = krypton::analyze(graph);
    check(impact.resources[0].changed_paths.size() == 1, "attribute diff");
    check(impact.resources[0].blast_radius.size() == 2, "transitive dependency blast radius");
    const auto json = krypton::to_json(impact);
    check(json.find("changed_paths") != std::string::npos && json.find("blast_radius") != std::string::npos, "JSON serialization");
    const auto sarif = krypton::to_sarif(impact);
    check(sarif.find("\"version\": \"2.1.0\"") != std::string::npos, "SARIF 2.1.0 envelope");
    check(sarif.find("\"ruleId\":\"RESOURCE_UPDATE\"") != std::string::npos, "SARIF rule mapping");
    check(sarif.find("\"name\":\"vpc\"") != std::string::npos, "SARIF resource location");
    check(sarif.find("\"executionSuccessful\": true") != std::string::npos, "SARIF invocation status");

    if (failures) return EXIT_FAILURE;
    std::cout << "All 18 KRYPTON checks passed\n";
    return EXIT_SUCCESS;
}
