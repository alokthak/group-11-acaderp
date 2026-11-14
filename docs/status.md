<!-- group-11 -->
# Shared project status

Updated: 14 November 2026. Maintainer: Alok Kumar Thakur.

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
- G4 integration and packaging documentation merged in PR #18 at `3bb2712`.
- Arjun's SAVE/LOAD implementation merged in PR #20 at `bb484ea`.

## Handoff

Alok added CHANGE and drafted the allocator design on the shared bonus branch
for Arjun's review. T59 exercises grade correction against the merged snapshot
format. Review the allocator design together and rebuild the archive from the
reviewed merge commit before upload.

## Gate history

| Gate | State | Commit / evidence |
| --- | --- | --- |
| G0 | Passed | Framework merged at `2c7a9f4` |
| G1 | Passed | Parser merged at `09edd1f`, combined local checks passed |
| G2 | Passed | Registrar/GPA merged at `54f238f` |
| G3 | Passed | PR #14 merged at `a6dae39`, integrated suite verified on `aee1559` |
| B0 | Pending review | SAVE/LOAD merged at `bb484ea`; CHANGE and allocator design ready for review |
| G4 | Passed | PR #18 merged at `3bb2712`; Linux ZIP rehearsal passed |
| G5 | Pending | Archive and upload verification |
