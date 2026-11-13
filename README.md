<!-- group-11 -->
# AcadERP - Group 11

C++17 Academic Records & Graduation Audit System.

| Member | Responsibility |
| --- | --- |
| Alok Kumar Thakur | Initial framework, command pipeline, Registrar and academic audits |
| Arjun Kapoor | Domain model, thesis lifecycle, course materials and eligibility |

## Current status: Phase 3 eligibility and academic queries

The CLI executes all eleven commands. REGISTER and ELIGIBLE share the E1–E7
eligibility rules. GRAD lists every unmet requirement in order. See
`docs/status.md` for integration and review status.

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
fixture count. The suite includes ten assignment fixtures, including the
unchanged official sample in `tests/T01.in` and `tests/T01.out`.

## Repository structure

```text
src/                    Required class declarations and executable scaffold
tests/unit/             Shared C++ contract checks
tests/smoke/            Empty/comment/LF/CRLF framework fixtures
tests/tooling/          Source guard regression tests
tests/T01.in/.out       Official sample
docs/design.md          Architecture and actual interface contracts
docs/decisions.md       Assumptions and unresolved questions
docs/team-workflow.md   Owners, branches, gates and review procedure
docs/status.md          Shared handoff and current gate status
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
6. Before the first successful COURSE, repeated PROGRAM commands update only the
   supplied keys. Credit settings are nonnegative integers and GPA thresholds
   range from 0.00 to 10.00 with two decimal places. A rejected PROGRAM keeps
   the previous settings.
7. An explicit SU prerequisite minimum must be S. An explicit minimum for a
   regular or thesis prerequisite must be a letter grade.
8. GRADE and CONVERT check the student, course, grade symbol, and grade type
   before applying the attempt and lifecycle rules. Thesis progress is routed to
   the latest attempt that started by the progress term. CONVERT targets the
   latest attempt by start term. Ties use the most recent registration.
9. A repeat in the same term can proceed after a final grade if E1–E7 permit
   it. Grading uses the most recently registered attempt in that term.
10. Graduation rule R5 succeeds if any counting thesis attempt has a final
    letter at or above the configured minimum. Passing a thesis for credit
    and meeting R5 are evaluated independently.
11. Anti-requisites are directional (E5). If A lists B as an anti-requisite,
    passing B blocks A. Passing A blocks B only if B also lists A.
12. The E6 credit limit counts every registration in the requested term,
    regardless of its grade. A thesis contributes credits only in its start term.
13. After a student uses their one improvement for a course, another improvement
    of a passing grade fails E2. A failed counting attempt can still qualify
    for a regular retake if the remaining checks pass.
14. A prerequisite must have a passing counting grade that meets its minimum
    (E4). For example, a failing E grade does not satisfy an explicit E minimum.

## Transcript format

`TRANSCRIPT <roll>` prints one line. An empty record prints
`TRANSCRIPT <roll> EMPTY`. Otherwise, each registration contributes
`<term> <course> <result>`, with entries separated by ` | `. Entries are
ordered by term, course code, then registration order for ties.
Results are grade symbols, PENDING, or the thesis state before conversion.
A converted thesis shows its final letter. For example:

```text
TRANSCRIPT R1 2025-1 CS101 A | 2025-2 CS499 IN_PROGRESS
```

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
