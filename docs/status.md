<!-- group-11 -->
# Shared project status

Updated: 12 November 2026. Maintainer: Alok Kumar Thakur.

## Current phase

- The shared framework merged in PR #2 at `2c7a9f4`.
- Arjun's domain model merged in PR #4 at `0ab2aa5`. The revised thesis progress
  behavior distinguishes duplicate terms from earlier ungraded terms.
- Alok's `feat/command-processing` branch starts from `0ab2aa5` and implements
  typed command parsing and recoverable syntax errors.
- G1 remains pending until command processing has been reviewed, merged and
  verified with the domain model.

## Handoff

Arjun's domain implementation is on main. Alok prepares the command-processing
PR and requests Arjun's review. After G1, Alok takes Registrar and GPA work and
Arjun takes course materials and the remaining thesis integration work.

The official sample is still under docs/acceptance. T50 verifies parser errors
and physical line numbers. Valid commands require the Phase 2 Registrar path
before the official sample can be executed end to end.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Passed | Framework merged at `2c7a9f4` |
| G1 | Pending integration | Domain merged at `0ab2aa5`; parser review and merge pending |
| G2 | Pending | Thesis + Registrar/GPA |
| G3 | Pending | Required behavior, official sample and >=10 fixtures |
| B0 | Pending | Conditional bonus readiness |
| G4 | Pending | Hardening and feature freeze |
| G5 | Pending | Archive and upload verification |
