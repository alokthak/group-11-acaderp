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
- Graduation and transcript queries merged in PR #14 at `a6dae39`.
- Domain hardening and eligibility assumptions merged in PR #16 at `aee1559`.

## Handoff

Alok prepares the integration and packaging PR for Arjun's review. The merged
baseline passed 20 input/output checks locally, including the unchanged official
sample and all 17 assignment fixtures. The G4 branch documents the 3,200-student
workload. The extracted rehearsal ZIP built on Linux aarch64 with GCC 15.2.0
and passed all 20 input/output checks, including T01, and the unit checks.
The ZIP contains 73 text files and retains the executable bit on run_tests.sh.
Rebuild the archive from the reviewed merge commit before upload.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Passed | Framework merged at `2c7a9f4` |
| G1 | Passed | Parser merged at `09edd1f`, combined local checks passed |
| G2 | Passed | Registrar/GPA merged at `54f238f` |
| G3 | Passed | PR #14 merged at `a6dae39`, integrated suite verified on `aee1559` |
| B0 | Pending | Conditional bonus readiness |
| G4 | Pending review | Domain hardening merged at `aee1559`; Linux ZIP rehearsal passed |
| G5 | Pending | Archive and upload verification |
