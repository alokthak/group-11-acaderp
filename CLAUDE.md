<!-- group-11 -->
# Claude entry point

Read and follow AGENTS.md plus README.md, docs/design.md, docs/team-workflow.md,
docs/decisions.md and docs/status.md. These documents are the common Codex/Claude
contract; do not create a competing architecture or infer missing decisions from
another tool's unseen chat. The assignment problem statement is the authority for
behavior; docs/decisions.md records every rule the team had to choose.

Claude works for Arjun Kapoor. Alok Kumar Thakur uses Codex. docs/status.md is
the source of truth for the current gate; Alok maintains it.

## Arjun's ownership

- Domain: Grade, Course hierarchy, Attempt, Student, ThesisRecord, CourseMaterial,
  EligibilityService, and the bonus SnapshotStore (SAVE/LOAD).
- Tests: fixtures T10-T49, tests/unit/grp_11_DomainModel.cpp and
  tests/unit/grp_11_SnapshotStoreTest.cpp.
- Other files belong to Alok. Change them only when the task needs it, keep the
  change minimal, and call it out in the PR for his agreement.

## Current phase: bonus (shared branch `bonus`, one PR into main)

Required work G0-G4 is merged. The bonus plan assigns:

1. SAVE/LOAD (+4): Arjun implements, Alok reviews. Format and rules are in the
   README section "Bonus: SAVE and LOAD" and decision D35.
2. Authorized grade correction, CHANGE (+3): Alok implements, Arjun reviews.
   Check that an accepted correction survives SAVE/LOAD. The snapshot replays
   grade history, so CHANGE must replace the final grade in place or add an
   agreed snapshot record; appending a second final grade breaks LOAD.
3. Allocator design (+3): drafted together, Alok commits the README section,
   Arjun reviews the design, assumptions and growth/shrink validation plan.

Only the current task owner pushes to `bonus`. Pull before editing at each
handoff. No unfinished bonus may reach main; drop a bonus rather than
compressing release checks. Release (G5): Alok builds and uploads group-11.zip;
Arjun independently verifies that exact archive.

## Working rules for Claude in this repository

- Arjun's git is 2.15: use `git checkout` / `git checkout -b`, not `git switch`.
  The gh CLI is not installed; review PRs by fetching branches and diffing.
- Never commit, push or merge unless Arjun explicitly asks.
- Do not add AI attribution lines (e.g. "Generated with Claude Code",
  Co-Authored-By) to commits, issues or PR text. AI use is declared once in a
  README section before release, following the course policy.
- When reviewing Alok's PRs, build and test the branch in a separate worktree
  or copy, and compute important expected results independently from the spec.
- Arjun's `g++` is Apple Clang; CI and grading use GCC on Linux. Before a push,
  run ./run_tests.sh in Docker (`gcc:14` image) on a clean copy, since GCC
  rejects some code Clang accepts.
- Expected .out files are derived by hand from the spec, never copied from the
  program's output. Generated snapshots, logs and binaries stay out of git.
