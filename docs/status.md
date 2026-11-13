<!-- group-11 -->
# Shared project status

Updated: 13 November 2026. Maintainer: Alok Kumar Thakur.

## Current phase

- The shared framework merged in PR #2 at `2c7a9f4`.
- Arjun's domain model merged in PR #4 at `0ab2aa5`. The revised thesis progress
  behavior distinguishes duplicate terms from earlier ungraded terms.
- The command parser merged in PR #6 at `09edd1f`.
- Arjun's course-material cloning merged in PR #8 at `9237b61`.
- The Registrar and GPA implementation merged in PR #10 at `54f238f`.
- Arjun's eligibility service merged in PR #12 at `99ab5e7`.
- Alok's `feat/graduation-queries` branch integrates eligibility into the CLI
  and adds graduation and transcript output.

## Handoff

Alok prepares the graduation-queries PR for Arjun's review. The unchanged
official sample is active as T01. T50–T58 cover parsing, grading, GPA,
eligibility, graduation and transcripts. After G3, verify the release build
and finish the submission checks.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Passed | Framework merged at `2c7a9f4` |
| G1 | Passed | Parser merged at `09edd1f`, combined local checks passed |
| G2 | Passed | Registrar/GPA merged at `54f238f` |
| G3 | Pending integration | Eligibility merged at `99ab5e7`, graduation-queries review and merge pending |
| B0 | Pending | Conditional bonus readiness |
| G4 | Pending | Hardening and feature freeze |
| G5 | Pending | Archive and upload verification |
