<!-- group-11 -->
# Shared project status

Updated: 4 November 2026. Maintainer: Alok Kumar Thakur.

## Current phase

- Local minimal bootstrap: main, commit `da65564`.
- Active implementation branch: `setup/project-framework`.
- G0 technical framework: local implementation/checks passed; see verification
  record below. Teammate review and the setup merge are still required.
- Arjun's GitHub username, collaborator acceptance and reviewer assignment: pending.
- Setup issue: user created it on GitHub; number/link not yet supplied locally.
- Framework PR, teammate approval, remote CI result and merge into main: pending.
- G0 is not passed; do not start dependent parallel feature implementation yet.
- No feature or bonus implementation is claimed complete.

## Next handoff

1. Alok reviews the local changes and check results.
2. Publish minimal main and setup branch when ready; open setup PR against main.
3. Record the actual issue number in the PR and link this branch to the issue.
4. Invite Arjun, request review, resolve interface questions and rerun checks.
5. Merge approved framework. Record the merged gate commit here.
6. Arjun branches feat/domain-model; Alok branches feat/command-processing from
   that same main commit.

## Verification record

Local environment: macOS arm64, Apple clang 17.0.0 invoked as g++, 4 November 2026.

- `./run_tests.sh`: passed. All public headers compile independently under the
  required flags; framework contracts verify 18 leaf errors, defaults and OOP
  interfaces and valid/invalid Term parsing/order; 3/3 smoke fixture checks pass,
  including stored CRLF input. Term is implemented at G0 to unblock both branches.
- Active assignment fixture count: **0**, honestly reported. Official sample
  has 27 input lines and 8 expected output lines, held for G3 activation.
- `python3 tools/check_repository.py`: passed source-only/naming validation.
- `python3 -m unittest discover -s tests/tooling -v`: 11 compliance tests, including
  staged-index versus working-tree contents, binary-disguised-as-output rejection
  and staged symlink rejection.
- Isolated source-only copy and exact staged Git export: built and passed active
  checks without local build products or .git; the export contained no build
  products. Runner failure behavior verified for incorrect expected
  stdout, missing expected output and nonzero program status.
- Substantive-command boundary verified: FATAL, exit 2, explicit unimplemented
  diagnostic. No ERP command functionality is falsely reported as complete.
- Linux CI: configured, **not run**. The local Docker daemon is not running, so
  there is no claimed local container/Linux result. Remote CI awaits publication.
- No remote push, PR, merge or teammate approval performed. Local commit hook is
  available but not installed automatically; staged-source checks are run manually.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Local technical checks passed; teammate review and merge pending | Setup branch |
| G1 | Not started | Domain + command pipeline |
| G2 | Not started | Thesis + Registrar/GPA |
| G3 | Not started | All required behavior + sample + >=10 fixtures |
| B0 | Not eligible yet | Conditional bonus readiness |
| G4 | Not started | Hardening and feature freeze |
| G5 | Not started | Exact archive and upload verified |
