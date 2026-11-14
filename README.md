<!-- group-11 -->
# AcadERP - Group 11

C++17 Academic Records & Graduation Audit System.

| Member | Responsibility |
| --- | --- |
| Alok Kumar Thakur | Initial framework, command pipeline, Registrar and academic audits |
| Arjun Kapoor | Domain model, thesis lifecycle, course materials and eligibility |

The CLI executes all eleven commands. REGISTER and ELIGIBLE share the E1–E7
eligibility rules. GRAD lists every unmet requirement in order.

## Build and checks

Requirements are a C++17 compiler available as `g++`, Make, a POSIX shell and
`diff`. From the extracted submission directory, run the following commands.

```sh
make
./run_tests.sh
```

The exact compiler flags are `-std=c++17 -Wall -Wextra -pedantic -Werror`.
`make` produces the ignored local executable `acaderp`; intermediates and the
unit test executables stay in `build/`. `make clean` removes the build products.

`./run_tests.sh` verifies the headers and typed error contracts and executes all
active stdout fixtures. It reports smoke checks separately from the assignment
fixture count. The suite includes 19 assignment fixtures, including the
unchanged official sample in `tests/T01.in` and `tests/T01.out`.

## Submission contents

```text
src/                    C++ headers and implementations
tests/unit/             Shared C++ contract checks
tests/smoke/            Empty/comment/LF/CRLF framework fixtures
tests/Tnn.in/.out       Assignment fixtures, including the official sample T01
Makefile                Build targets
run_tests.sh            Test runner
README.md               Build instructions, design, assumptions and performance
```

## Design summary

`CommandParser -> typed Command -> Registrar -> domain objects/services`.
Registrar owns students, catalogue and rules. Courses use runtime polymorphism;
Student owns attempts and provides the sole counting-attempt lookup;
ThesisRecord encapsulates thesis state. EligibilityService owns ordered E1-E7
checks; AcademicAudit owns shared GPA/credit calculations and academic queries.
Neither service prints. The command layer formats results.

CourseMaterial has an owning polymorphic `clone()` contract. GPA inputs,
thresholds and rounded outputs use integers. Mutating commands validate their
inputs before committing changes. The command loop reports typed errors and
continues processing the next line.

## Assumptions

1. The test runner starts with its interpreter line, followed by `# group-11`.
2. Blank/comment detection currently ignores leading spaces/tabs and CR line
   endings. Leading whitespace before `#` is treated as an ignored comment.
3. `Grade::isFinal()` describes a symbol (`I` is temporary); thesis finality comes
   from ThesisRecord state, not a progress symbol's `isFinal()` value.
4. A terminated thesis is a closed failed attempt with no letter grade, earned
   credits, or GPA contribution.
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
11. Anti-requisites apply in one direction: registering a course is blocked
    (E5) only when a course on its own ANTI list is passed.
12. E6 counts every registration in the requested term, whatever its grade.
    A thesis counts toward the load only in its start term.
13. Grade improvement is used once per course. A further retake of a passed
    course gives E2. A retake after a failed (E/F) improvement attempt is an
    ordinary retake and is not an improvement.
14. An explicit prerequisite minimum still requires a passing grade. An
    omitted minimum is D for regular and thesis prerequisites and S for SU.
15. The counting attempt is the latest finalized attempt by academic term.
    Registration order breaks ties. A pending or incomplete attempt leaves the
    previous result in force.
16. PROGRAM accepts a subset of its options. Each key can appear once per
    command. COURSE accepts one PRE list and one ANTI list in either order.
17. A repeated I receives E_GRADE_FINAL. For an open thesis, a second progress
    grade for an already graded term receives E_GRADE_FINAL. An earlier term
    with no recorded grade receives E_THESIS_TRANSITION.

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

## Bonus: SAVE and LOAD

`SAVE <file>` writes the complete record set to a text snapshot. `LOAD <file>`
replaces the current records with the snapshot's contents. Both print nothing
on success. The file name is one token.

The snapshot holds the PROGRAM settings, the course catalogue, every student,
and every attempt in registration order with its improvement flag, full grade
history (including `I`), thesis progress grades and conversion:

```text
ACADERP-SNAPSHOT 1
PROGRAM total=20 elective=3 mingpa=5.00 thesis_min_grade=C thesis_min_credits=10 thesis_min_gpa=6.00 maxload=12
COURSE CS101 REGULAR 4 CORE
COURSE CS102 REGULAR 4 CORE PRE=CS101:C
COURSE CS499 THESIS 8 CORE PRE=CS102
STUDENT 2023CS01 Asha
ATTEMPT 2023CS01 CS101 2024-1 0
GRADE 2024-1 A
ATTEMPT 2023CS01 CS499 2025-1 0
PROGRESS 2025-1 S
CONVERT A-
END
```

`GRADE`, `PROGRESS` and `CONVERT` lines belong to the `ATTEMPT` above them.
Courses are written prerequisites first, and students in roll order.

- LOAD restores records without re-running E1–E7, because they were valid
  when created. Every grade is still re-applied through the course and thesis
  rules, so a file that breaks them is rejected.
- LOAD builds the new records separately and replaces the current ones only
  after the whole file is valid. A failed LOAD changes nothing.
- SAVE writes a new, uniquely named temporary file beside `<file>` and then
  renames it into place. A failed SAVE removes only that temporary file and
  never damages an existing snapshot or any other file.
- A snapshot may hold any number of finished attempts per course, but at most
  one open attempt (pending, `I` or unfinished thesis) per student and course,
  matching E3. A snapshot that breaks this is rejected.
- A file that cannot be opened, read or written gives `E_FILE`. A malformed or
  inconsistent snapshot gives `E_SNAPSHOT`. Both derive from
  `PersistenceException`, since the assignment defines no codes for them.

T17 and `tests/unit/grp_11_SnapshotStoreTest.cpp` cover a round trip into a
fresh registrar, failed loads and saves, and 22 kinds of malformed snapshot.

## Bonus: authorized grade corrections

`CHANGE DEAN <roll> <course> <term> <new-grade> <reason words...>` silently
corrects a final grade. The literal DEAN token is case-sensitive and assumes
trusted assignment scripts. The term identifies the registration (the start
term for a thesis). If multiple attempts match, the latest registration wins.
The replacement must be final and valid for the course type. The command
joins the reason words with single spaces.

Each successful correction adds a line to `grade-changes.log` in the working
directory. The line contains epoch seconds, DEAN, the quoted roll and course,
the term, the old and new grades, and the quoted reason. The program replaces
the log atomically before applying the correction. An audit write failure
preserves the grade. Use one AcadERP process per working directory.

Ordinary GRADE and CONVERT retain their lifecycle rules. A correction replaces
the final grade in the snapshot data and preserves other history, including
any prior I and thesis progress. SAVE and LOAD carry the corrected grade.
The separate audit log records the previous grade and remains in place when
LOAD restores an older snapshot. SAVE rejects the audit log as a destination.

Wrong authority returns E_CHANGE_AUTH. An attempt without a final grade or a
nonfinal replacement returns E_CHANGE_STATE. A missing reason returns E_PARSE.
Audit failures use E_FILE. Existing lookup and grade validation errors apply.
T59 tests corrections for regular, SU, and thesis grades, rejected changes,
ordinary grade immutability, and the SAVE/LOAD round trip.

## Performance

Student and course lookups use hash tables with expected O(1) lookup time.
With A attempts for one student, finding a counting attempt takes O(A).
If F distinct courses have finalized attempts, GPA and earned-credit audits
take O(A × (F + 1)) because they scan the history for each course. Graduation
also scans the catalogue and checks counting attempts for core and mandatory SU
courses. Transcript sorting takes O(A log A) with sufficient auxiliary memory.
Storage grows with the catalogue, student records, and recorded attempts.

On an Apple M4 Pro with 24 GB RAM running macOS arm64, a synthetic run processed
3,200 students and 108,815 commands against a catalogue of 14 courses. Each
student registered for 12 regular courses, one SU course, and one thesis,
received grades, and ran ELIGIBLE, GPA, AVG, and GRAD. Three runs using Apple
Clang 17 with the Makefile flags took 0.5910, 0.5890, and 0.5849 seconds,
including process startup and captured I/O. All 12,800 query responses matched
the expected results in each run.

The 0.5890-second median is well within one hour for this workload. Longer
attempt histories and a larger catalogue increase audit costs. This measurement
covers a single process with generated input held in memory.

## Bonus: student allocator design

At present the Registrar uses an ordinary `std::unordered_map` to own students.
For larger cohorts, use a C++17 `std::pmr::memory_resource` to pool the map's
small, single-node allocations. Forward larger requests, including bucket
arrays, to the upstream allocator. The map still owns the objects and calls
their constructors and destructors.

Use slabs of 256 aligned slots per size and alignment class as a starting
point. Each slab tracks its live slot count and has its own free list.
Maintain a list of slabs with a free slot so allocation can reuse one before
requesting a new block. Record the owning slab in slot metadata. A small
allocation or return then uses a constant-time free-list operation once the
size class is selected.

On student removal, the map destroys the student and releases its attempt
history before returning the node slot. Release a slab when its last live
slot is returned, retaining at most one empty slab per size class for
near-term growth. Live nodes keep their addresses. After a large batch of
removals, the map can request a smaller bucket array with `rehash(0)`.
Partially occupied slabs can retain unused slots, and returning an empty slab
to the upstream allocator may leave its memory cached by that allocator.

Keep the resource alive until all containers that use it have been destroyed.
For LOAD, build and validate a new state together with its own resource. Swap
the owners of the whole states after validation, then destroy the old
containers before releasing their resource. This preserves LOAD's failure
guarantee and avoids swapping maps with unequal allocator resources.

To evaluate a prototype, compare the default allocator and the slab design
over repeated growth and shrink cycles. Grow beyond 3,000 students, erase
clustered and scattered groups, and grow again. Measure peak and retained
memory, upstream allocation counts, and insertion and erasure latency.
Verify that each erased student is destroyed exactly once, references to
remaining students stay valid, and only empty slabs are released.

## Submission and source safety

The submission archive is **group-11.zip** and contains the source and tests
listed above. Expected `.out` files are text fixtures. The test runner retains
its executable permission. Compile `acaderp` after extraction and keep build
outputs out of the archive and GitHub.
