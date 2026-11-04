<!-- group-11 -->
# Group 11 branch and gate workflow

Alok uses Codex; Arjun uses Claude. Repository documents are shared memory.
Human ownership and approval are required regardless of which tool writes code.
GitHub Free/private protection is not enforced; follow the rules manually.

## Phase sequence

| Phase / target | Arjun | Alok | Gate / merge sequence |
| --- | --- | --- | --- |
| 0 / 3-4 Nov | Review interfaces; prepare expected results | `setup/project-framework` | G0: compile/check; Arjun approves; merge setup |
| 1 / 5-6 Nov | `feat/domain-model`: Grade, courses, Attempt, Student | `feat/command-processing`: parser using shared Term, command loop/formatting | G1: domain merges first; parser updates and verifies |
| 2 / 7-9 Nov | `feat/thesis-materials`: lifecycle and cloning | `feat/registrar-gpa`: commands, regular/SU grading, GPA/credits | G2: thesis merges first; Registrar wiring updates and verifies |
| 3 / 10-11 Nov | `feat/eligibility`: full E1-E7, repeats/improvement | `feat/graduation-queries`: AVG, GRAD, TRANSCRIPT, Registrar delegation | G3: eligibility merges first; queries update; official sample and >=10 fixtures pass |
| 4 / 12-13 Nov | `test/domain-robustness` | `test/integration-compliance` | G4: robustness/compliance complete; feature freeze starts 14 Nov |
| Release / 14-16 Nov | Independent domain/package review | Linux release checks, ZIP and upload | G5: exact archive verified and portal receipt confirmed |

All dates are November 2026. Gates, not dates alone, authorize dependent work.
Local technical success is not a replacement for the teammate's review.

## File ownership

- Arjun: Grade, Course hierarchy, Attempt, Student, ThesisRecord, CourseMaterial,
  EligibilityService and their future .cpp files; tests T10-T49.
- Alok: Term, Command/CommandParser, main, Registrar, ProgramRules, AcademicAudit,
  exceptions/shared types, build/runner/tooling/configuration; tests T50-T89.
- T01: unchanged official sample, promoted from docs/acceptance/ at G3.
- Alok maintains docs/status.md to avoid competing status edits. Other shared
  documents change through reviewed PRs.
- A file's primary owner is responsible for integration, not exclusive knowledge.
  The other member reviews all substantial behavior.

## Working in parallel

Start each phase's branches from the same merged gate commit. Compile against
agreed declarations while the teammate implements their methods. Test components
independently; end-to-end claims wait for real dependencies and integration.
Do not write competing fake implementations of a teammate's class into main.

Keep domain, parser, eligibility and audit implementations in separate files.
Arjun's eligibility PR does not rewrite Registrar.cpp; Alok adds delegation after
the service merges. Services share Student::countingAttempt and AcademicAudit
GPA/credits instead of copying formulas or interpreting history independently.

At each gate, review/merge one PR, update the second with current main, rerun
affected/full integration checks and then merge it. Small completed changes can
merge earlier; never merge an unfinished branch simply to meet a date.

## When to wait

- Before G0: Arjun reviews/plans/tests; implementation waits for the baseline.
- Before G1: end-to-end domain/parser tests wait for real model implementations.
- Before G2: E7/graduation implementation waits for shared GPA/credit contracts
  and integrated thesis behavior. Research/test design can proceed independently.
- Before G3: full REGISTER/ELIGIBLE integration waits for EligibilityService;
  bonuses and final-correctness claims wait for all required behavior.
- If an API must change, pause only dependent edits and agree a contract PR.
- If finished early, review/test/document your work or help investigate a defect;
  do not modify another owner's files or invent a next-phase interface.

## PR routine

1. Create/claim an issue with acceptance tests and dependencies. The setup issue
   exists on GitHub; its number is not yet recorded locally. Do not invent it.
2. From updated main, create the assigned task branch. Commit/push source-only
   changes and open a draft PR early.
3. Before committing: inspect staged files/diff and run the staged-source guard.
   Each clone can install the optional local hook with tools/install_hooks.sh.
4. Before merging: incorporate origin/main and run make, ./run_tests.sh,
   repository checks and relevant tooling tests. No silent expected failures.
5. Request the other member's review. They check actual behavior and independently
   calculate important expected results. Fix findings before approval.
6. Author merges after explicit approval and passing checks. Update status/gate
   commit; both start subsequent branches from the resulting main.

Use `Closes #<actual-number>` in the PR when known. Do not put an unfilled issue
placeholder in a published closing reference. No force-pushing shared branches,
routine direct pushes to main or automatic merges before human review.

For the empty-repository bootstrap only, Alok creates a minimal source-only main
commit, then branches setup/project-framework. This gives the framework PR a
valid base. All framework changes remain on the setup branch until review.

## Bonuses: conditional 12-13 Nov window

Start only after G3 and a shared B0 readiness check: required hardening has no
blocking defect, tests are green and the work fits before feature freeze.

1. Arjun: `bonus/save-load` (+4), round-trip and invalid-load state safety.
2. Alok: `bonus/dean-grade-change` (+3), authorized CHANGE, reason and audit log.
3. Together: `bonus/allocator-design` (+3), after clarifying expected scope.

Agree serialization/history/authorized mutation contracts first. Merge SAVE/LOAD,
update CHANGE, then test their interactions. Work sequentially or reduce scope
if records/history cannot be separated safely. No incomplete bonus in final main.
Drop bonuses before compressing required hardening or release verification.

## Daily sync and release

Spend 10-15 minutes on branch/commit, completed work, planned interface changes
and blockers. Keep source-only draft PRs visible; separate chat memories do not
replace repository records. Each author explains one normal and one failure
case; both must understand all OOP, arithmetic and exception concepts.

Freeze features on 14 Nov. Test clean Linux checkout and then the actual ZIP.
Package only reviewed source/text deliverables; README must be self-contained.
Final name group-11.zip. Alok uploads; Arjun is backup and independent checker.
Target verified completion 8:00 pm IST on 16 Nov, before the stated 8:59 pm cutoff;
confirm official portal timezone and receipt. Do not include PDFs or compiled
files, CI artifacts, .git, local logs or caches in submission.
