<!-- group-11 -->
# Shared architecture and interface contract

Status: proposed G0 baseline; Arjun's human review is pending. Declarations are
real compile-checked contracts, not claims that feature implementations exist.

## Boundaries

1. CommandParser accepts one line and returns `optional<Command>`. Ignored input
   gives nullopt; Phase 1 syntax failures throw ParseException. It does not mutate
   records or write output. Phase 0 deliberately throws logic_error for any
   substantive line, exposing unfinished work via the outer FATAL guard.
   Term is implemented at G0 as a small shared value type so Arjun can construct
   and test attempts without waiting for Phase 1 parser implementation.
2. Command is a variant of eleven typed command structures. Entity IDs and grade
   symbols stay strings until their owning validation stage; Term has a separate
   validated factory. Do not move entity/state checks into token parsing and
   accidentally change documented error precedence.
3. Registrar is the command-facing facade and owns the catalogue, students and
   ProgramRules. Queries delegate to AcademicAudit; registration permission
   delegates to EligibilityService. The command layer eventually formats output.
4. Domain classes implement invariants. No command handler changes thesis state
   directly; ThesisRecord is its only mutation owner. Student exposes const
   records and explicit addAttempt; Registrar is the coordinating friend for
   command mutations. Explicit domain operations also enable independent tests.

## Ownership and lifetime

- Namespace: `acaderp`.
- Catalogue: `unordered_map<string, unique_ptr<Course>>` keyed by course code.
- Students: `unordered_map<string, Student>` keyed by roll number.
- Student owns `vector<Attempt>`. Attempts store course IDs, not owning pointers.
- Thesis attempts own optional ThesisRecord; grades/history are value objects.
- A counting-attempt pointer is non-owning. Do not retain it across mutation of
  that Student; appending/replacing history may invalidate views.
- No mutable service references are exposed to parser/formatters. Query inputs
  are const. Material clones own independent data and use virtual destruction.

## Grade and course contract - Arjun

- `Grade::fromSymbol(string_view) -> Grade`: only factory; unknown symbol throws
  InvalidGradeSymbolException. No public default constructor or setters.
- `symbol()`, `text()`, `points()`, `isPass()`, `isFinal()` are const queries.
  `points()` returns optional<int>: S/X/I do not acquire invented GPA points.
  `isFinal()` refers to symbol finality, not thesis state.
- CourseDefinition records type/category/credits and prerequisite/anti-requisite
  IDs. An omitted prerequisite minimum stays nullopt until resolved using the
  referenced course's type (D for letter courses, S for SU).
- Course has pure virtual `validateGrade(Grade, GradeOperation)`, `countsInGpa`
  and `earnsCredits`; RegularCourse, SuCourse and ThesisCourse override them.
- GradeOperation distinguishes GRADE from CONVERT so symbol/type validation
  has a single policy. Registrar still validates the registration and lifecycle.
- Course-level validation does not replace catalogue-aware prerequisite checks.

## Attempt, Student and thesis contract - Arjun

- `Attempt(courseCode, type, term, improvement)` represents one registration.
- `isOpen()`, `isFinal()`, `isFailed()` distinguish pending/I, closed regular/SU,
  active thesis, terminated thesis and converted thesis states.
- `finalGrade()` returns a const optional grade: pending/I/unconverted/terminated
  states have no final letter/SU result. Grade history retains I replacements;
  thesis history additionally retains progress terms in ThesisRecord.
- Thesis letters live only in ThesisRecord; Attempt::finalGrade delegates there
  for thesis attempts. Do not maintain two independently mutable final letters.
- A TERMINATED thesis is a final/closed failed attempt without a GPA letter.
  Do not synthesize E or F to satisfy a convenience API.
- `Student::countingAttempt(courseCode) -> const Attempt*` is the sole selector.
  Latest pending/I registrations do not displace a previous final result. Decide
  exact chronology semantics in the decision log before implementing selection.
- `hasUsedImprovement(courseCode)` must consider history; do not infer it solely
  from the current counting attempt. EligibilityDecision carries whether an
  accepted new registration uses the one improvement entitlement.
- Attempt::submitGrade/convertThesis and Student::addAttempt are explicit public
  domain operations, enabling domain tests before Registrar exists. They must
  preserve their local invariants; production commands still go through Registrar
  for catalogue-aware validation. No mutable vector or thesis-state setter exists.
- ThesisRecord exposes `submitProgress(term, grade)` and `convert(grade)`.
  It validates transition ordering before any change to state/history.
- Optional ThesisRecord means Attempt remains value-copyable; use validated
  candidates and noexcept swaps/moves where needed for the strong guarantee.

## AcademicAudit contract - Alok

- `tryGpa(Student, CourseCatalogue) -> optional<GpaSummary>` returns nullopt when
  no GPA-eligible counting grades exist. Internal domain errors still propagate.
- `gpa(...) -> GpaSummary` throws NoGpaDataException when tryGpa is empty.
- GpaSummary includes integer weightedPoints, eligibleCredits and
  roundedHundredths. Thresholds are integer hundredths too.
- Half-up: `(200*n + d) / (2*d)` using integer division and checked intermediate
  arithmetic. Reject/handle overflow rather than introducing floating point.
- `earnedCredits(...)` is the shared credit query for audits and thesis entry.
- `averageGrade(...)`, `graduation(..., rules)` and `transcript(...)` are read-only.
  GraduationResult.failures is ordered R1-R7; empty means YES. Transcript ordering
  and formatting must be documented before G3.
- Services return data. They never print `GPA`, `AVG`, `GRAD` or diagnostic lines.

## EligibilityService contract - Arjun

`evaluate(roll, courseCode, term, students, catalogue, rules, audit)` checks:

1. E1 student then course existence: typed unknown-entity exception.
2. E2 already passed, except permitted improvement.
3. E3 open same-course registration.
4. E4 prerequisite counting grades/minimums.
5. E5 passed anti-requisites.
6. E6 term credit load; thesis counts only in its start term.
7. E7 thesis entry credits/GPA and no other open/passed thesis.

Return EligibilityDecision with optional failure (E2-E7) and improvement flag.
No failure means eligible. Only an allowed decision may mark improvement true.
Use AcademicAudit for E7; do not duplicate arithmetic. ELIGIBLE formats the
decision. REGISTER calls `throwForFailure` on a rejected decision, mapping the
same first failure to its typed RegistrationException, then commits an allowed
registration. No exception-driven E2-E7 control flow inside ELIGIBLE.

## Registrar contract - Alok

Public declarations cover configureProgram, addCourse, addStudent, registerCourse,
submitGrade, convertThesis and five queries. IDs are validated before dereference.
PROGRAM parses candidate rules before replacing state and is allowed only before
any COURSE. Keep defaults from ProgramRules; syntax/policy edge cases are logged.

For each mutation, complete syntax, entity, domain and allocation-sensitive
preparation before committing. `vector::push_back` and replacement can throw:
"validate first" alone does not prove the strong exception guarantee. Use a
temporary/copy of affected state and a safe final commit as appropriate. Do not
copy the entire database automatically for every command. Tests must prove that
errors leave grades, attempts, entitlement flags, histories and rules unchanged.

## Command boundary and exceptions

The loop counts every physical line, including blanks/comments. Phase 1 supports
LF/CRLF, exact syntax and E_PARSE. It catches `ErpException&` once per command,
prints `ERROR <line> <CODE>` to stdout and a readable message to stderr, then
continues. All 18 leaf exceptions have fixed codes and five family bases. Throw
by value. One outer main guard catches unexpected errors, prints FATAL and exits
2; the only catch-all is there.

Expected query formats are specified in the problem; do not print banners/prompts
or use floating-point formatting for GPA. An ordinary GRADE cannot change final
grades. Bonus CHANGE is a separate later authorized workflow, not a relaxation
of normal restrictions.

## Material cloning - Arjun, Phase 2

Abstract CourseMaterial defines clone returning unique_ptr<CourseMaterial> plus
const syllabus/notes/assignments access and explicit mutation operations.
BasicCourseMaterial owns strings/vectors by value. Prove independent ownership by
changing the clone's syllabus and adding notes/assignments, then checking the
original. No file I/O or external materials are needed for this requirement.

## Interface changes

Discuss a changed signature with the other member first. Record the reason and
affected consumers in the issue/PR; merge a narrow contract change; both branches
incorporate the new main before dependent implementation continues. Do not let
Codex and Claude independently replace the same contract.
