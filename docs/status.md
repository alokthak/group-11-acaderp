<!-- group-11 -->
# Shared project status

Updated: 13 November 2026. Maintainer: Alok Kumar Thakur.

## Current phase

- The shared framework merged in PR #2 at `2c7a9f4`.
- Arjun's domain model merged in PR #4 at `0ab2aa5`. The revised thesis progress
  behavior distinguishes duplicate terms from earlier ungraded terms.
- The command parser merged in PR #6 at `09edd1f`.
- Arjun's course-material cloning merged in PR #8 at `9237b61`.
- Alok's `feat/registrar-gpa` branch implements Phase 2 command execution and GPA.

## Handoff

Alok prepares the Registrar/GPA PR for Arjun's review. After G2, Arjun takes
eligibility and Alok takes graduation and transcript queries. T50–T53 cover
parser errors and the implemented command flows. The official sample remains
under docs/acceptance until ELIGIBLE and GRAD are integrated.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Passed | Framework merged at `2c7a9f4` |
| G1 | Passed | Parser merged at `09edd1f`, combined local checks passed |
| G2 | Pending integration | Materials merged at `9237b61`, Registrar/GPA review and merge pending |
| G3 | Pending | Required behavior, official sample and >=10 fixtures |
| B0 | Pending | Conditional bonus readiness |
| G4 | Pending | Hardening and feature freeze |
| G5 | Pending | Archive and upload verification |
