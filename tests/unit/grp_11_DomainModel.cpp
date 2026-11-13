// group-11
// Domain-model unit checks (Phases 1-2, Arjun): Grade, Course hierarchy, Attempt,
// Student counting attempt, ThesisRecord transitions and CourseMaterial deep
// copies. Expected values are derived from the specification rules, not from
// running the code.
#include "grp_11_Attempt.h"
#include "grp_11_Course.h"
#include "grp_11_CourseMaterial.h"
#include "grp_11_Exceptions.h"
#include "grp_11_Grade.h"
#include "grp_11_Student.h"
#include "grp_11_Term.h"
#include "grp_11_ThesisRecord.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

using namespace acaderp;

int checks = 0;

void require(bool condition, const std::string& message) {
    ++checks;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Error, typename Action>
void requireThrows(Action action, const std::string& code, const std::string& message) {
    ++checks;
    try {
        action();
    } catch (Error& error) {
        if (error.code() != code) {
            throw std::runtime_error(message + ": wrong code " + error.code());
        }
        return;
    }
    throw std::runtime_error(message + ": no exception");
}

Grade g(const char* symbol) { return Grade::fromSymbol(symbol); }
Term t(const char* text) { return Term::parse(text); }

CourseDefinition def(const char* code, CourseType type, CreditCount credits,
                     CourseCategory category = CourseCategory::Core) {
    return CourseDefinition{code, type, credits, category, {}, {}};
}

void testGrades() {
    const char* letters[] = {"A", "A-", "B", "B-", "C", "C-", "D", "E", "F"};
    const int points[] = {10, 9, 8, 7, 6, 5, 4, 2, 0};
    for (int index = 0; index < 9; ++index) {
        const Grade grade = g(letters[index]);
        require(grade.text() == letters[index], "grade text round-trip");
        require(grade.points() == points[index], std::string("points for ") + letters[index]);
        require(grade.isFinal(), "letters are final symbols");
        require(grade.isPass() == (points[index] >= 4), "D or better passes");
    }
    require(g("S").isPass() && !g("X").isPass() && !g("I").isPass(), "S/X/I pass rules");
    require(!g("S").points() && !g("X").points() && !g("I").points(), "no points for S/X/I");
    require(!g("I").isFinal() && g("S").isFinal() && g("X").isFinal(), "only I is temporary");
    for (const char* bad : {"", "a", "A+", "G", "AA", "s", "B -", "P"}) {
        requireThrows<GradeException>([&] { g(bad); }, "E_GRADE_SYMBOL",
                                      std::string("reject symbol '") + bad + "'");
    }
}

void testCourses() {
    const RegularCourse regular(def("CS101", CourseType::Regular, 4));
    const SuCourse su(def("NSS", CourseType::Su, 0, CourseCategory::MandatorySu));
    const ThesisCourse thesis(def("CS499", CourseType::Thesis, 8));
    const Course& base = regular; // Virtual behaviour through a base reference.

    base.validateGrade(g("A"), GradeOperation::Submission);
    base.validateGrade(g("I"), GradeOperation::Submission);
    requireThrows<GradeException>([&] { base.validateGrade(g("S"), GradeOperation::Submission); },
                                  "E_GRADE_TYPE", "regular rejects S");
    requireThrows<GradeException>([&] { base.validateGrade(g("A"), GradeOperation::Conversion); },
                                  "E_GRADE_TYPE", "regular cannot convert");
    require(base.countsInGpa(g("F")) && base.earnsCredits(g("D")) && !base.earnsCredits(g("E")),
            "regular GPA/credit rules");

    su.validateGrade(g("S"), GradeOperation::Submission);
    su.validateGrade(g("I"), GradeOperation::Submission);
    requireThrows<GradeException>([&] { su.validateGrade(g("A"), GradeOperation::Submission); },
                                  "E_GRADE_TYPE", "SU rejects letters (sample line 14)");
    require(!su.countsInGpa(g("S")) && su.earnsCredits(g("S")) && !su.earnsCredits(g("X")),
            "SU never in GPA");

    thesis.validateGrade(g("S"), GradeOperation::Submission);
    thesis.validateGrade(g("A-"), GradeOperation::Conversion);
    requireThrows<GradeException>([&] { thesis.validateGrade(g("A"), GradeOperation::Submission); },
                                  "E_GRADE_TYPE", "thesis GRADE takes S/X only");
    requireThrows<GradeException>([&] { thesis.validateGrade(g("I"), GradeOperation::Submission); },
                                  "E_GRADE_TYPE", "thesis GRADE rejects I");
    requireThrows<GradeException>([&] { thesis.validateGrade(g("S"), GradeOperation::Conversion); },
                                  "E_GRADE_TYPE", "thesis CONVERT needs a letter");

    requireThrows<EntityException>([] { RegularCourse c(def("Z", CourseType::Regular, 0)); },
                                   "E_COURSE_DEF", "regular credits must be >= 1");
    requireThrows<EntityException>([] { RegularCourse c(def("Z", CourseType::Regular, 25)); },
                                   "E_COURSE_DEF", "credits must be <= 24");
    requireThrows<EntityException>(
        [] { RegularCourse c(def("Z", CourseType::Regular, 3, CourseCategory::MandatorySu)); },
        "E_COURSE_DEF", "MANDATORY_SU only for SU");
    requireThrows<EntityException>([] { ThesisCourse c(def("Z", CourseType::Thesis, 0)); },
                                   "E_COURSE_DEF", "thesis credits must be >= 1");
    const std::unique_ptr<Course> owned = std::make_unique<SuCourse>(def("Y", CourseType::Su, 24));
    require(owned->credits() == 24 && owned->type() == CourseType::Su, "SU 24 credits allowed");
}

void testRegularAttempt() {
    Attempt attempt("CS101", CourseType::Regular, t("2024-1"), false);
    require(attempt.isOpen() && !attempt.isFinal() && !attempt.finalGrade(), "pending is open");
    requireThrows<GradeException>([&] { attempt.submitGrade(t("2024-2"), g("A")); },
                                  "E_NOT_REGISTERED", "wrong term");
    attempt.submitGrade(t("2024-1"), g("I"));
    require(attempt.isOpen() && attempt.gradeHistory().size() == 1, "I keeps attempt open");
    requireThrows<GradeException>([&] { attempt.submitGrade(t("2024-1"), g("I")); },
                                  "E_GRADE_FINAL", "second I rejected");
    attempt.submitGrade(t("2024-1"), g("B"));
    require(attempt.isFinal() && attempt.finalGrade()->symbol() == GradeSymbol::B,
            "I replaced by final grade");
    require(attempt.gradeHistory().size() == 2, "history keeps I and replacement");
    requireThrows<GradeException>([&] { attempt.submitGrade(t("2024-1"), g("A")); },
                                  "E_GRADE_FINAL", "final grade is immutable");
    require(attempt.finalGrade()->symbol() == GradeSymbol::B && attempt.gradeHistory().size() == 2,
            "failed GRADE leaves state unchanged");
    requireThrows<GradeException>([&] { attempt.convertThesis(g("A")); }, "E_GRADE_TYPE",
                                  "convert on regular attempt");

    Attempt failed("CS102", CourseType::Regular, t("2024-1"), false);
    failed.submitGrade(t("2024-1"), g("E"));
    require(failed.isFinal() && failed.isFailed(), "E is a final failure");
}

void testThesisRecord() {
    ThesisRecord thesis(t("2025-1"));
    require(thesis.state() == ThesisState::Registered, "starts REGISTERED");
    requireThrows<GradeException>([&] { thesis.convert(g("A")); }, "E_THESIS_TRANSITION",
                                  "cannot convert from REGISTERED");
    requireThrows<GradeException>([&] { thesis.submitProgress(t("2024-3"), g("S")); },
                                  "E_THESIS_TRANSITION", "term before registration");
    thesis.submitProgress(t("2025-1"), g("S")); // Registration term itself is allowed.
    require(thesis.state() == ThesisState::InProgress, "S -> IN_PROGRESS");
    requireThrows<GradeException>([&] { thesis.submitProgress(t("2025-1"), g("S")); },
                                  "E_GRADE_FINAL", "repeated term already graded");
    requireThrows<GradeException>([&] { thesis.submitProgress(t("2025-1"), g("X")); },
                                  "E_GRADE_FINAL", "repeated term with a different symbol");
    require(thesis.state() == ThesisState::InProgress && thesis.progressHistory().size() == 1,
            "rejected repeat leaves state unchanged");
    thesis.submitProgress(t("2025-2"), g("X"));
    require(thesis.state() == ThesisState::AtRisk, "X -> AT_RISK");
    requireThrows<GradeException>([&] { thesis.convert(g("A")); }, "E_THESIS_TRANSITION",
                                  "cannot convert AT_RISK");
    thesis.submitProgress(t("2025-3"), g("S"));
    require(thesis.state() == ThesisState::InProgress, "S recovers AT_RISK");
    thesis.submitProgress(t("2026-1"), g("X")); // Not consecutive with the earlier X.
    require(thesis.state() == ThesisState::AtRisk, "non-consecutive X stays AT_RISK");
    thesis.submitProgress(t("2026-2"), g("S"));
    requireThrows<GradeException>([&] { thesis.convert(g("S")); }, "E_GRADE_TYPE",
                                  "convert needs letter");
    thesis.convert(g("A-"));
    require(thesis.state() == ThesisState::Final && thesis.finalGrade()->symbol() ==
                                                        GradeSymbol::AMinus,
            "IN_PROGRESS -> FINAL");
    require(thesis.progressHistory().size() == 5, "ordered progress history kept");
    requireThrows<GradeException>([&] { thesis.submitProgress(t("2026-3"), g("S")); },
                                  "E_GRADE_FINAL", "FINAL rejects progress");
    requireThrows<GradeException>([&] { thesis.convert(g("B")); }, "E_GRADE_FINAL",
                                  "FINAL rejects re-conversion");

    // A skipped earlier term has no grade, so it is a chronology error, not a repeat.
    ThesisRecord gap(t("2025-1"));
    gap.submitProgress(t("2025-3"), g("S"));
    requireThrows<GradeException>([&] { gap.submitProgress(t("2025-2"), g("S")); },
                                  "E_THESIS_TRANSITION", "ungraded earlier term");
    require(gap.state() == ThesisState::InProgress && gap.progressHistory().size() == 1,
            "rejected out-of-order term leaves state unchanged");

    ThesisRecord doomed(t("2025-1"));
    doomed.submitProgress(t("2025-1"), g("X"));
    doomed.submitProgress(t("2025-2"), g("X"));
    require(doomed.state() == ThesisState::Terminated, "two consecutive X terminate");
    requireThrows<GradeException>([&] { doomed.submitProgress(t("2025-3"), g("S")); },
                                  "E_THESIS_TERMINATED", "TERMINATED rejects progress");
    requireThrows<GradeException>([&] { doomed.convert(g("A")); }, "E_THESIS_TERMINATED",
                                  "TERMINATED rejects conversion");
    require(doomed.progressHistory().size() == 2 && !doomed.finalGrade(),
            "terminated thesis has no invented letter");
}

void testThesisAttempt() {
    Attempt attempt("CS499", CourseType::Thesis, t("2025-1"), false);
    require(attempt.thesisRecord().has_value() && attempt.isOpen(), "thesis attempt open");
    attempt.submitGrade(t("2025-1"), g("S"));
    require(attempt.isOpen() && !attempt.finalGrade(), "IN_PROGRESS still open");
    attempt.convertThesis(g("A-"));
    require(attempt.isFinal() && !attempt.isFailed() &&
                attempt.finalGrade()->symbol() == GradeSymbol::AMinus,
            "converted thesis delegates final grade");

    Attempt terminated("CS499", CourseType::Thesis, t("2025-1"), false);
    terminated.submitGrade(t("2025-1"), g("X"));
    terminated.submitGrade(t("2025-2"), g("X"));
    require(terminated.isFinal() && terminated.isFailed() && !terminated.finalGrade(),
            "terminated = closed failure without letter");
}

void testCountingAttempt() {
    Student student("2023CS01", "Asha");
    require(student.countingAttempt("CS101") == nullptr, "no attempts -> none");

    Attempt first("CS101", CourseType::Regular, t("2024-1"), false);
    first.submitGrade(t("2024-1"), g("F"));
    student.addAttempt(first);
    student.addAttempt(Attempt("CS101", CourseType::Regular, t("2024-2"), false));
    const Attempt* counting = student.countingAttempt("CS101");
    require(counting != nullptr && counting->term() == t("2024-1"),
            "pending repeat does not displace earlier final");

    Attempt worse("CS102", CourseType::Regular, t("2024-1"), false);
    worse.submitGrade(t("2024-1"), g("C-"));
    student.addAttempt(worse);
    Attempt improved("CS102", CourseType::Regular, t("2024-3"), true);
    improved.submitGrade(t("2024-3"), g("D")); // Later final counts even if worse.
    student.addAttempt(improved);
    counting = student.countingAttempt("CS102");
    require(counting != nullptr && counting->finalGrade()->symbol() == GradeSymbol::D,
            "latest final attempt counts even if worse");
    require(student.hasUsedImprovement("CS102") && !student.hasUsedImprovement("CS101"),
            "improvement history tracked per course");

    // Registration order differs from term order: term order wins.
    Attempt later("HS201", CourseType::Regular, t("2025-1"), false);
    later.submitGrade(t("2025-1"), g("B"));
    Attempt earlier("HS201", CourseType::Regular, t("2024-1"), false);
    earlier.submitGrade(t("2024-1"), g("E"));
    student.addAttempt(later);
    student.addAttempt(earlier);
    require(student.countingAttempt("HS201")->term() == t("2025-1"),
            "academic term order, not submission order");
    require(student.attempts().size() == 6, "all history retained");
}

// Spec 5.1: clone() gives a deep copy, so a new instructor can modify their
// copy without affecting the original. Edit both sides and check isolation.
void testCourseMaterial() {
    BasicCourseMaterial original("CS101 syllabus v1");
    original.addLectureNote("L1 intro");
    original.addAssignment("A1 basics");

    // Use the clone only through the abstract base, as a caller would.
    const std::unique_ptr<CourseMaterial> copy = original.clone();
    require(copy != nullptr && copy.get() != &original, "clone is a new object");
    require(copy->syllabus() == "CS101 syllabus v1" &&
                copy->lectureNotes() == std::vector<std::string>{"L1 intro"} &&
                copy->assignments() == std::vector<std::string>{"A1 basics"},
            "clone starts with identical content");
    require(copy->syllabus().data() != original.syllabus().data() &&
                &copy->lectureNotes() != &original.lectureNotes() &&
                &copy->assignments() != &original.assignments(),
            "clone owns separate storage");

    // The new instructor edits the copy; the original must not change.
    copy->setSyllabus("CS101 syllabus v2 (new instructor)");
    copy->addLectureNote("L2 extra");
    copy->addAssignment("A2 project");
    require(original.syllabus() == "CS101 syllabus v1" &&
                original.lectureNotes().size() == 1 && original.assignments().size() == 1,
            "editing the clone leaves the original unchanged");

    // Editing the original afterwards must not leak into the copy either.
    original.addLectureNote("L2 original");
    require(copy->lectureNotes() == std::vector<std::string>{"L1 intro", "L2 extra"} &&
                copy->assignments() == std::vector<std::string>{"A1 basics", "A2 project"},
            "editing the original leaves the clone unchanged");

    // A clone of a clone is also independent (virtual dispatch through the base).
    const std::unique_ptr<CourseMaterial> second = copy->clone();
    second->addAssignment("A3 extra");
    require(copy->assignments().size() == 2 && second->assignments().size() == 3,
            "clone of a clone is independent");
}

} // namespace

int main() {
    try {
        testGrades();
        testCourses();
        testRegularAttempt();
        testThesisRecord();
        testThesisAttempt();
        testCountingAttempt();
        testCourseMaterial();
        std::cout << "PASS domain model (" << checks << " checks)\n";
        return 0;
    } catch (std::exception& error) {
        std::cerr << "FAIL domain model: " << error.what() << '\n';
        return 1;
    }
}
