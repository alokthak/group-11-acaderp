<!-- group-11 -->
# AcadERP - Group 11

C++17 Academic Records & Graduation Audit System.

| Member | Responsibility |
| --- | --- |
| Alok Kumar Thakur | Initial framework, command pipeline, Registrar and academic audits |
| Arjun Kapoor | Domain model, thesis lifecycle, course materials and eligibility |

## Current status: Phase 0 framework

This is a compilable framework, **not the finished ERP**. Domain classes and
services have shared declarations, with their implementations assigned to later
branches. The exception hierarchy, defaults, validated Term value type, parser scaffold and
outer command/error boundaries are present.

Empty input, blank lines and comment lines are accepted. Any substantive command
currently reaches an explicit unimplemented boundary: stdout is `FATAL`, stderr
explains the framework limitation, and the process exits with status 2. This is
deliberate development behavior, not the final command contract. Phase 1 replaces
the parser boundary; Phase 2 adds real command execution.

The technical G0 checks can pass locally, but **G0 is not complete until Arjun
reviews the interfaces and the framework PR is merged**. His GitHub identity and
review assignment are pending. No teammate identity is fabricated in this repo.

## Build and checks

Requirements: a C++17 compiler available as `g++`, Make, a POSIX shell and `diff`.
Development compliance tools additionally use Python 3 with no third-party
packages. No IDE-specific configuration or package manager is required.

```sh
make
./run_tests.sh
python3 tools/check_repository.py
python3 -m unittest discover -s tests/tooling -v
```

The exact compiler flags are `-std=c++17 -Wall -Wextra -pedantic -Werror`.
`make` produces the ignored local executable `acaderp`; intermediates and the
framework contract test executable stay in ignored `build/`.
`make clean` removes those named build products. A GitHub Actions workflow is
prepared for a clean Linux run after pushing; local success does not establish
that the remote workflow has run.

`./run_tests.sh` verifies the headers and typed error contracts and executes all
active stdout fixtures. It reports smoke checks separately from the assignment
fixture count. There are not ten assignment fixtures yet: that is a G3 goal.
The official sample stays unchanged in `docs/acceptance/` until G3.

## Repository structure

```text
src/                    Required class declarations and executable scaffold
tests/unit/             Shared C++ contract checks
tests/smoke/            Empty/comment/LF/CRLF framework fixtures
tests/tooling/          Source guard regression tests
docs/acceptance/        Official sample, activated in tests/ at G3
docs/design.md          Architecture and actual interface contracts
docs/decisions.md       Assumptions and unresolved questions
docs/team-workflow.md   Owners, branches, gates and review procedure
docs/status.md          Shared handoff and remaining G0 work
tools/                 Source-only guard and optional local hook installer
.github/workflows/     Linux build/test checks; no binary uploads
```

## Design summary

`CommandParser -> typed Command -> Registrar -> domain objects/services`.
Registrar owns students, catalogue and rules. Courses use runtime polymorphism;
Student owns attempts and provides the sole counting-attempt lookup;
ThesisRecord encapsulates thesis state. EligibilityService owns ordered E1-E7
checks; AcademicAudit owns shared GPA/credit calculations and academic queries.
Neither service prints. The command layer formats results.

CourseMaterial has an owning polymorphic `clone()` contract. GPA inputs,
thresholds and rounded outputs use integers. Mutating commands must provide the
strong exception guarantee when implemented. See `docs/design.md` for signatures,
lifetimes, implementation boundaries and error handling.

## Team workflow

Alok first completes `setup/project-framework`. Arjun reviews it before merging.
After G0, Arjun starts `feat/domain-model` and Alok starts
`feat/command-processing` from the same merged baseline. Follow
`docs/team-workflow.md` for later phases and mandatory team review.

GitHub Free does not enforce branch protection for this private repository.
Approval before merging is currently a team rule, even if the UI permits bypass.
Both Codex and Claude must read the same repository design/workflow documents;
their separate chat histories are not shared project requirements.

## Assumptions

1. Shell files retain a shebang on line 1 and `# group-11` on line 2. Confirm this
   interpretation of the initial-comment rule with course staff before release.
2. Blank/comment detection currently ignores leading spaces/tabs and CR line
   endings. Leading whitespace before `#` is treated as an ignored comment.
3. `Grade::isFinal()` describes a symbol (`I` is temporary); thesis finality comes
   from ThesisRecord state, not a progress symbol's `isFinal()` value.
4. A terminated thesis is represented as a closed failed attempt without an
   invented E/F letter; it gives no credits or GPA. Confirm remaining multi-attempt
   thesis interpretations before implementing them.
5. Term accepts any four-digit year, including 0000, since the supplied syntax
   specifies YYYY without a minimum year. Sessions must be 1, 2 or 3.
6. Counting-attempt order, repeat chronology, PROGRAM edge cases, transcript
   details and simultaneous-error precedence need decisions before their owning
   features are implemented. No hidden implementation policy is claimed here.

The decision log is `docs/decisions.md`. Mirror all final resolved assumptions
here so the submission README is self-contained. Explicit specification rules and
instructor clarifications override team assumptions.

## Performance

Planned: hash-based student/course lookup, per-student owned attempt history,
linear counting-attempt/history scans initially, and shared read-only audit
calculations. Hash lookups are expected O(1), not a worst-case guarantee.
Document actual costs and measurements after implementing the algorithms.

Before release, discuss workloads exceeding 3,000 students within an hour.
Record command mix, registrations per student, catalogue size, compiler, hardware,
elapsed time and limitations. A population of 3,000 alone is not a throughput
measurement. Do not claim benchmark results that have not been measured; introduce
caching only with correct invalidation and demonstrated need.

## Submission and source safety

Final deliverables: `src/`, Makefile, at least ten `tests/Tnn.in`/`.out` pairs,
`run_tests.sh` and a self-contained README. Other required source/text data must
be explicitly reviewed. Final archive: **group-11.zip**.

No compiled binaries or generated executables may be committed or uploaded,
including on feature branches, in releases or as CI artifacts. The required shell
runner is source code; keep its executable permission. Do not ignore `*.out`:
expected-output fixtures are required text files.

Before each commit/push:

```sh
git status --short
git diff --cached --name-status
git diff --cached
python3 tools/check_repository.py --staged
```

Optionally install the local pre-commit guard with `./tools/install_hooks.sh`.
Each member installs it in their own clone. It does not overwrite a different
existing hook. Hooks are a safeguard, not a substitute for inspecting the diff;
CI runs after upload and cannot prevent the first prohibited push.

The plan targets feature freeze on 14 November and verified upload by 8:00 pm
IST on 16 November 2026. The supplied instructions say to start uploading before
8:59 pm; confirm portal timezone and leave a recovery buffer. Bonuses are
conditional on required correctness and hardening; no bonus is implemented yet.
