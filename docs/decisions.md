<!-- group-11 -->
# Assumptions and decisions

Explicit assignment requirements and instructor clarifications take precedence.
Record final policies here and mirror them into README's Assumptions section.
Do not silently turn a pending question into implemented behavior.

## Agreed framework choices

| ID | Choice | Reason / impact |
| --- | --- | --- |
| D01 | C++17, namespace acaderp, .h headers, standard library only | Clean Linux portability and common contracts |
| D02 | Registrar owns catalogue/students; attempts store IDs | Clear ownership and no dangling course ownership |
| D03 | One Student counting-attempt query | Consistent GPA, credit, eligibility and graduation rules |
| D04 | Integer hundredths and checked integer arithmetic | Exact half-up GPA and threshold behavior |
| D05 | Eligibility returns E2-E7 decisions, E1 throws | Shared REGISTER/ELIGIBLE precedence without exception-driven query control |
| D06 | Services return data; command layer formats | Exact stdout and independent domain testing |
| D07 | Contract-only domain declarations at G0 | Stable interfaces without implementing Arjun's later tasks |
| D08 | Shell shebang first, group comment immediately after | Required direct script execution; instructor confirmation still pending |
| D09 | Initial comment detection permits leading whitespace before # | Natural token-separated input; document as an assumption |
| D10 | Terminated thesis has no invented letter grade | Closed failure for repeats; no GPA/credits before conversion |
| D11 | Official sample waits outside active suite until G3 | Honest green early checks without skipping active failures |
| D12 | No remote push/merge during initial local implementation | Review the source-only framework before publishing |
| D13 | Term factory/comparison implemented at G0 | Unblocks both branches; syntax allows four-digit years 0000-9999 and sessions 1-3 |

## Domain-model policies (proposed in feat/domain-model; Alok to review)

| ID | Policy | Tests |
| --- | --- | --- |
| D14 | Counting attempt = final attempt with the latest term; equal terms resolve to the later registration. Pending/I/active thesis never displace an earlier result. | DomainModel testCountingAttempt |
| D15 | Grade-type check runs before lifecycle checks (e.g. CONVERT with S on a FINAL thesis gives E_GRADE_TYPE, not E_GRADE_FINAL). Unknown symbol (E_GRADE_SYMBOL) precedes both. | testCourses, testThesisRecord |
| D16 | I may be recorded once on a pending attempt; a second I gives E_GRADE_FINAL. | testRegularAttempt |
| D17 | CONVERT on a non-thesis course gives E_GRADE_TYPE. FINAL thesis rejects GRADE/CONVERT with E_GRADE_FINAL; TERMINATED with E_THESIS_TERMINATED; REGISTERED/AT_RISK conversion with E_THESIS_TRANSITION. | testThesisRecord |
| D18 | Thesis progress term may equal the registration term (official sample line 20); a second progress grade for an already-graded term gives E_GRADE_FINAL (checked before chronology); an ungraded term earlier than the latest progress, or before registration, gives E_THESIS_TRANSITION. | testThesisRecord |
| D19 | Course constructors reject invalid definitions with E_COURSE_DEF: credits 1-24 (0-24 for SU), MANDATORY_SU only for SU. | testCourses |
| D20 | A converted thesis letter earns credits only if it passes (D or better); R5's minimum grade is a separate check. | testCourses |
| D21 | Attempt::gradeHistory holds regular/SU submissions; thesis progress history lives only in ThesisRecord. | testThesisAttempt |

## Command processing policies

| ID | Policy |
| --- | --- |
| D22 | PROGRAM accepts a nonempty subset of known keys. Omitted keys retain their current values, initially the defaults. Duplicate keys, malformed values, and non-letter thesis minima are syntax errors. |
| D23 | PROGRAM GPA tokens require one or two whole digits and two decimal places, including 10.00. Integral tokens accept an optional sign and must fit the shared signed 64-bit integer type. Numeric course credit bounds belong to course validation. |
| D24 | COURSE permits one PRE and one ANTI clause in either order. Each requires a nonempty comma-separated list. Explicit PRE minima must be known grade symbols. Catalogue existence, self-reference and type-specific minimum rules are checked after parsing. |

## Registrar policies

| ID | Policy |
| --- | --- |
| D25 | PROGRAM can update settings until the first successful COURSE. It accepts nonnegative credit settings and GPA thresholds from 0.00 to 10.00. The previous settings survive a rejected update. |
| D26 | GRADE and CONVERT validate student, course, grade symbol and grade type before registration and lifecycle checks. GRADE routes thesis progress to the latest attempt started by the supplied term. CONVERT uses the latest thesis attempt by start term. Later registrations win ties. |
| D27 | Explicit PRE minimum is S for an SU prerequisite and a letter for regular/thesis prerequisites. Omissions are resolved during eligibility using the specified defaults. |
| D28 | A same-term repeat after a final grade is allowed when E1–E7 permit it. GRADE uses the latest registration in the matching term. |
| D29 | Graduation R5 examines counting attempts and succeeds if any counting thesis has a final letter at or above the minimum. Credit and GPA rules remain independent. |
| D30 | TRANSCRIPT is a one-line list of all attempts, ordered by term and course code, with registration order breaking ties. The README defines the exact format. |

## Eligibility policies (feat/eligibility, Arjun)

| ID | Policy | Tests |
| --- | --- | --- |
| D31 | Anti-requisites are checked in one direction: E5 looks only at the requested course's own ANTI list. | T15, DomainModel testEligibility |
| D32 | E6 counts every registration in the requested term, including graded and failed ones. A thesis counts only in its start term. | T14, T15 |
| D33 | Improvement is used once per course. Retaking a passed course after that gives E2 even if its grade is C- or D. A retake after a failed improvement attempt is an ordinary retake. | T13 |
| D34 | An explicit prerequisite minimum also requires a passing grade; an omitted minimum is D for regular/thesis and S for SU. | T14, testEligibility |

## Bonus policies

| ID | Policy | Tests |
| --- | --- | --- |
| D35 | SAVE/LOAD use a versioned line-based snapshot (format in README). LOAD restores records without re-running eligibility but re-applies every grade through domain validation, and replaces state only when the whole file is valid. SAVE writes a new uniquely named temporary file (exclusive create) and renames it; failure removes only that file. A snapshot may not hold two open attempts for one student and course (E3 invariant). New codes E_FILE and E_SNAPSHOT form a PersistenceException family. The grade-change audit log is separate: SAVE does not copy it and LOAD does not modify it. | T17, SnapshotStoreTest |
| D36 | CHANGE requires a literal DEAN token and a nonempty single-line reason. It corrects the final grade on the latest registration matching the course and term. It writes a separate audit record before applying the correction. Snapshot grammar remains version 1 and saves the corrected final grade. | T59 |
| D37 | The allocator bonus is a design described in the README. It proposes pooled student nodes and empty-slab reclamation. Runtime containers use the standard allocator. | Design review and proposed growth/shrink benchmark |

## Resolve before the dependent feature is implemented

| Question | Owner / deadline | Required action |
| --- | --- | --- |
| Whether shebang then group comment satisfies literal initial-comment rule | Alok / before release | Ask course staff; retain a directly runnable runner |
| Exact counting-attempt chronology when submitted terms are out of order | Both / before Student implementation | Choose justified policy if unspecified; test it |
| Overflow bounds and performance workload | Alok / before G3/G4 | Checked integer operations and honest measurement plan |
| Course AI/disclosure policy, repo access, portal timezone | Both / early, before release | Verify official course instructions |

No instructor confirmation is claimed in this log. Add dated evidence/references
when a question is answered; update affected tests and interfaces deliberately.
