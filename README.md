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
- Emits text, JSON or SARIF 2.1.0; configurable threshold returns exit code 3.
- Runs locally and never applies infrastructure or calls cloud APIs.

## Quick start
Requirements: CMake 3.20+, C++23 compiler, pkg-config and json-c development headers.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/krypton examples/plan.json
./build/krypton --json --fail-on 200 examples/plan.json
./build/krypton --sarif --fail-on 200 examples/plan.json > krypton.sarif
terraform show -json tfplan | ./build/krypton --sarif --fail-on 200 -
```

## Expected terminal report

For the checked-in fixture, the action weights produce one replacement (45), one deletion (60) and one update (10), for a total score of 115:

```text
KRYPTON | Terraform change risk
Score 115 / severity critical
Create 0 Update 1 Replace 1 Delete 1 Read 0 No-op 0 Forget 0
aws_db_instance.primary [replace]
aws_s3_bucket.audit [delete]
aws_iam_role.runtime [update]
[medium] aws_db_instance.primary — Resource will be replaced; review replacement semantics. (45)
[high] aws_s3_bucket.audit — Resource will be destroyed. (60)
[low] aws_iam_role.runtime — Resource attributes will change. (10)
[critical] PLAN — Plan score meets or exceeds configured failure threshold. (115)
```

The fixture reaches the default threshold of 60, so the command is expected to exit with status **3**. CI is configured to execute the text command and assert that exit status. This is the deterministic expected output from the checked-in fixture, not a claim that a hosted CI run has already completed.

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

## SARIF and code scanning
`--sarif` emits a SARIF 2.1.0 document with stable rule identifiers, severity levels, resource logical locations and score metadata. The output can be uploaded to GitHub Code Scanning with `github/codeql-action/upload-sarif` after the KRYPTON command completes. Keep Terraform plan artifacts access-controlled: plan JSON may contain sensitive values even though KRYPTON's report omits them.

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
        +----> SARIF 2.1.0
        |
        v
CI threshold decision
```

## GitHub Actions integration

Produce the plan JSON in one job, upload it as an artifact, then call the reusable workflow. The example assumes your Terraform setup and credentials are already configured:

```yaml
name: Terraform risk
on: [workflow_dispatch, pull_request]

jobs:
  plan:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      # Configure Terraform and credentials before these commands.
      - run: terraform plan -out=tfplan
      - run: terraform show -json tfplan > tfplan.json
      - uses: actions/upload-artifact@v4
        with:
          name: terraform-plan
          path: tfplan.json

  risk:
    needs: plan
    uses: vantacorehq/KRYPTON/.github/workflows/terraform-risk.yml@main
    with:
      artifact_name: terraform-plan
      plan_file: tfplan.json
      fail_on: 60
```

The reusable workflow downloads the artifact, builds KRYPTON from source, and analyzes the supplied JSON. The threshold is an action-weight score, not a probability estimate. A score at or above the threshold intentionally fails the job with exit code 3. Terraform plan JSON can contain sensitive values; restrict artifact access and retention accordingly.

## Scope
KRYPTON inspects before/after structures for changed paths and unknown-after paths. Blast radius is derived only from explicit `depends_on` declarations; implicit dependencies are not inferred. It does not load custom policy packs or approve/apply infrastructure. Scores are operational heuristics, not provider-aware impact predictions. CI currently targets Ubuntu.

## Security
- No cloud credentials or network access required by the analyzer.
- Attribute values are excluded from reports.
- Terraform plan files remain sensitive artifacts; handle them accordingly.

## Benchmarks
No throughput or latency figures are published yet. Benchmark numbers will be added only after running a reproducible workload on a documented machine; unmeasured figures would be misleading.

## License
MIT.
