<p align="center"><img src="assets/banner.svg" alt="KRYPTON — Infrastructure Change Intelligence" width="100%"></p>

<p align="center"><b>Deterministic risk analysis for Terraform infrastructure changes.</b><br>Catch destructive plans before they reach production.</p>

<p align="center">
<img alt="C++23" src="https://img.shields.io/badge/C%2B%2B-23-00599C?style=flat-square">
<img alt="MIT" src="https://img.shields.io/badge/license-MIT-56e0c3?style=flat-square">
<img alt="Local-first" src="https://img.shields.io/badge/runtime-local--first-4c9cff?style=flat-square">
</p>

## Why KRYPTON
KRYPTON turns Terraform plan JSON into a deterministic, explainable risk report for local review and CI gates.

- Classifies create, update, delete, replacement, read, no-op and forget actions.
- Scores actions with a transparent weighted model.
- Reports changed attribute paths and unknown-after paths without exposing values.
- Preserves declared dependency edges and computes transitive downstream impact.
- Emits text or JSON; configurable threshold returns exit code 3.
- Runs locally and never applies infrastructure or calls cloud APIs.

## Quick start
Requirements: CMake 3.20+, C++23 compiler, pkg-config and json-c development headers.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/krypton examples/plan.json
./build/krypton --json --fail-on 60 examples/plan.json
terraform show -json tfplan | ./build/krypton --json -
```

## Risk model
Score is an auditable action-weight sum, not a probability of outage.

| Action | Weight |
|---|---:|
| create | 2 |
| update | 10 |
| forget | 25 |
| replace | 45 |
| delete | 60 |
| read / no-op | 0 |

Default threshold: 60. Exit codes: 0 accepted, 2 invalid input or usage, 3 threshold reached.

## Architecture

<p align="center"><img src="assets/architecture.svg" alt="KRYPTON analysis pipeline" width="100%"></p>

```text
Terraform plan JSON
        |
        v
Validation + action classification
        |
        +----> Attribute path diff (values never emitted)
        |
        +----> Explicit dependency graph
        |             |
        |             v
        |      Transitive impact
        v
Deterministic risk scoring
        |
        +----> Text report
        +----> JSON report
        |
        v
CI threshold decision
```

## Scope
KRYPTON inspects before/after structures for changed paths and unknown-after paths. Blast radius is derived only from explicit `depends_on` declarations; implicit dependencies are not inferred. It does not load custom policy packs or approve/apply infrastructure. Scores are operational heuristics, not provider-aware impact predictions. CI currently targets Ubuntu.

## Security
- No cloud credentials or network access required by the analyzer.
- Attribute values are excluded from reports.
- Terraform plan files remain sensitive artifacts; handle them accordingly.

## License
MIT.
