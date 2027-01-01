# Validation contract

The CI workflow configures a Release build with CMake and Ninja, compiles the C++23 targets with warnings enabled, runs the CTest suite, and executes the JSON CLI smoke test.

The analyzer test suite covers action classification, score weights, duplicate dependency normalization, malformed input, missing required fields, unsupported actions, trailing whitespace, threshold findings, nested attribute-path differences, and transitive impact through declared dependencies.

## Exit codes

- `0`: the plan is below the configured threshold.
- `2`: input or command-line usage is invalid.
- `3`: the plan score meets or exceeds the configured threshold.

Changed attribute values are not included in output. Only paths are emitted.
