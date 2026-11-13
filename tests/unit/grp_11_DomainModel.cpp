// group-11
// Domain-model unit checks (Phases 1-3, Arjun): Grade, Course hierarchy, Attempt,
// Student counting attempt, ThesisRecord transitions, CourseMaterial deep
// copies and E1-E7 eligibility. Expected values are derived from the specification rules, not from
// running the code.
#include "grp_11_AcademicAudit.h"
#include "grp_11_Attempt.h"
#include "grp_11_Course.h"
#include "grp_11_CourseMaterial.h"
#include "grp_11_EligibilityService.h"
#include "grp_11_Exceptions.h"
#include "grp_11_Grade.h"
#include "grp_11_Student.h"
#include "grp_11_Term.h"
#include "grp_11_ThesisRecord.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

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

// ---- Eligibility (E1-E7) ------------------------------------------------------

Attempt graded(const char* code, CourseType type, const char* term, const char* symbol,
               bool improvement = false) {
    Attempt attempt(code, type, t(term), improvement);
    attempt.submitGrade(t(term), g(symbol));
    return attempt;
}

Attempt thesis(const char* term, const char* first, const char* second,
               const char* letter, const char* code = "TH") {
    Attempt attempt(code, CourseType::Thesis, t(term), false);
    if (first) {
        attempt.submitGrade(t(term), g(first));
    }
    if (second) {
        // Second progress grade goes in session 1 of the following year.
        const std::string next = std::to_string(std::stoi(term) + 1) + "-1";
        attempt.submitGrade(t(next.c_str()), g(second));
    }
    if (letter) {
        attempt.convertThesis(g(letter));
    }
    return attempt;
}

void testEligibility() {
    CourseCatalogue catalogue;
    const auto add = [&](CourseDefinition definition) {
        const std::string code = definition.code;
        switch (definition.type) {
        case CourseType::Regular:
            catalogue.emplace(code, std::make_unique<RegularCourse>(definition));
            break;
        case CourseType::Su:
            catalogue.emplace(code, std::make_unique<SuCourse>(definition));
            break;
        case CourseType::Thesis:
            catalogue.emplace(code, std::make_unique<ThesisCourse>(definition));
            break;
        }
    };
    const auto R = CourseType::Regular;
    add(def("P1", R, 4));
    add(CourseDefinition{"P2", R, 4, CourseCategory::Core, {{"P1", GradeSymbol::C}}, {}});
    add(def("SU1", CourseType::Su, 2, CourseCategory::MandatorySu));
    add(CourseDefinition{"P3", R, 3, CourseCategory::Core, {{"SU1", std::nullopt}}, {"P4"}});
    add(def("P4", R, 3, CourseCategory::Elective));
    add(def("X5", R, 5, CourseCategory::Open));
    add(CourseDefinition{"TH", CourseType::Thesis, 8, CourseCategory::Core,
                         {{"P1", std::nullopt}}, {}});
    add(def("TH2", CourseType::Thesis, 8));

    ProgramRules rules;
    rules.maximumTermLoad = 10;
    rules.thesisMinimumCredits = 4;
    rules.thesisMinimumGpa = 600;

    std::unordered_map<std::string, Student> students;
    const auto student = [&](const std::string& roll, std::vector<Attempt> attempts) {
        Student value(roll, roll);
        for (auto& attempt : attempts) {
            value.addAttempt(std::move(attempt));
        }
        students.emplace(roll, std::move(value));
    };
    const EligibilityService service;
    const AcademicAudit audit;
    // 0 = eligible, otherwise the k of Ek.
    const auto check = [&](const char* roll, const char* course, const char* term) {
        const auto decision = service.evaluate(roll, course, t(term), students, catalogue,
                                               rules, audit);
        return decision.failure ? static_cast<int>(*decision.failure) : 0;
    };
    const auto improvement = [&](const char* roll, const char* course, const char* term) {
        return service.evaluate(roll, course, t(term), students, catalogue, rules, audit)
            .improvement;
    };

    student("NEW", {});
    student("PEND", {Attempt("P1", R, t("2024-1"), false)});
    Attempt incomplete("P1", R, t("2024-1"), false);
    incomplete.submitGrade(t("2024-1"), g("I"));
    student("INC", {incomplete});
    student("CMINUS", {graded("P1", R, "2024-1", "C-")});
    student("C", {graded("P1", R, "2024-1", "C")});
    student("IMPF", {graded("P1", R, "2024-1", "D"), graded("P1", R, "2024-2", "F", true)});
    student("IMPD", {graded("P1", R, "2024-1", "D"), graded("P1", R, "2024-2", "D", true)});
    student("FAIL", {graded("P1", R, "2024-1", "E")});
    student("SUX", {graded("SU1", CourseType::Su, "2024-1", "X")});
    student("SUS", {graded("SU1", CourseType::Su, "2024-1", "S")});
    student("ANTI", {graded("SU1", CourseType::Su, "2024-1", "S"),
                     graded("P4", R, "2024-1", "B")});
    student("ANTIF", {graded("SU1", CourseType::Su, "2024-1", "S"),
                      graded("P4", R, "2024-1", "F")});
    student("LOAD", {graded("P1", R, "2024-1", "A"), Attempt("X5", R, t("2024-1"), false)});
    student("THLOAD", {graded("P1", R, "2023-1", "A"), thesis("2024-1", "S", nullptr, nullptr)});
    student("THOK", {graded("P1", R, "2023-1", "A")});
    student("THGPA", {graded("P1", R, "2023-1", "D")});
    student("THOPEN", {graded("P1", R, "2023-1", "A"), thesis("2024-1", nullptr, nullptr, nullptr)});
    student("THTERM", {graded("P1", R, "2023-1", "A"), thesis("2024-1", "X", "X", nullptr)});
    student("THPASS", {graded("P1", R, "2023-1", "A"), thesis("2024-1", "S", nullptr, "B")});
    student("THFAIL", {graded("P1", R, "2023-1", "A"), thesis("2024-1", "S", nullptr, "F")});
    student("OPENP2", {Attempt("P2", R, t("2024-1"), false)});

    // E1 throws; the student is checked before the course.
    requireThrows<ErpException>([&] { check("NOBODY", "P1", "2024-1"); },
                                "E_UNKNOWN_STUDENT", "E1 unknown student");
    requireThrows<ErpException>([&] { check("NOBODY", "NONE", "2024-1"); },
                                "E_UNKNOWN_STUDENT", "E1 student before course");
    requireThrows<ErpException>([&] { check("NEW", "NONE", "2024-1"); },
                                "E_UNKNOWN_COURSE", "E1 unknown course");

    require(check("NEW", "P1", "2024-1") == 0, "fresh student may take P1");
    require(!improvement("NEW", "P1", "2024-1"), "first registration is not improvement");

    // E2 and the improvement rule.
    require(check("C", "P1", "2024-2") == 2, "C is passed and not improvable: E2");
    require(check("CMINUS", "P1", "2024-2") == 0, "C- may be improved");
    require(improvement("CMINUS", "P1", "2024-2"), "C- repeat is flagged as improvement");
    require(check("IMPD", "P1", "2024-3") == 2, "improvement used once only: E2");
    require(check("IMPF", "P1", "2024-3") == 0, "failed improvement attempt counts: retake");
    require(!improvement("IMPF", "P1", "2024-3"), "retake after a fail is not improvement");
    require(check("FAIL", "P1", "2024-2") == 0, "retake after E is allowed");
    require(check("SUS", "SU1", "2024-2") == 2, "S on SU is passed: E2");
    require(check("SUX", "SU1", "2024-2") == 0, "X on SU may be retaken");
    require(check("THPASS", "TH", "2025-1") == 2, "passed thesis: E2");

    // E3: pending, I, and active thesis are open registrations.
    require(check("PEND", "P1", "2024-2") == 3, "pending registration: E3");
    require(check("INC", "P1", "2024-2") == 3, "I is still open: E3");
    require(check("THOPEN", "TH", "2025-1") == 3, "active thesis: E3");
    require(check("OPENP2", "P2", "2024-2") == 3, "E3 is checked before E4");

    // E4: counting attempt passed, at or above the minimum (default D, S for SU).
    require(check("NEW", "P2", "2024-1") == 4, "missing prerequisite: E4");
    require(check("CMINUS", "P2", "2024-2") == 4, "C- below explicit minimum C: E4");
    require(check("C", "P2", "2024-2") == 0, "C meets minimum C");
    require(check("FAIL", "TH", "2024-2") == 4, "failed prerequisite: E4");
    require(check("THGPA", "TH", "2024-1") != 4, "D meets the default minimum");
    require(check("SUX", "P3", "2024-2") == 4, "SU prerequisite needs S: E4");

    // E5: an anti-requisite blocks only when passed.
    require(check("ANTI", "P3", "2024-2") == 5, "passed anti-requisite: E5");
    require(check("ANTIF", "P3", "2024-2") == 0, "failed anti-requisite does not block");
    require(check("SUS", "P3", "2024-2") == 0, "no anti-requisite taken");

    // E6: all registrations in the term count; a thesis only in its start term.
    require(check("LOAD", "P4", "2024-1") == 6, "4 + 5 + 3 > 10: E6");
    require(check("LOAD", "P4", "2024-2") == 0, "other term is unaffected");
    require(check("NEW", "P4", "2024-1") == 0, "3 <= 10");
    require(check("THLOAD", "P4", "2024-1") == 6, "thesis counts in its start term: 8 + 3");
    require(check("THLOAD", "P4", "2024-2") == 0, "thesis does not count in later terms");
    rules.maximumTermLoad = 12;
    require(check("LOAD", "P4", "2024-1") == 0, "load exactly maxload (12) is allowed");
    rules.maximumTermLoad = 24;

    // E7: earned credits, rounded GPA, and no other open or passed thesis.
    require(check("THOK", "TH", "2024-1") == 0, "4 credits and GPA 10.00: eligible");
    require(check("THGPA", "TH", "2024-1") == 7, "GPA 4.00 below 6.00: E7");
    require(check("NEW", "TH2", "2024-1") == 7, "no credits and no GPA: E7");
    require(check("THOPEN", "TH2", "2025-1") == 7, "another thesis is open: E7");
    require(check("THPASS", "TH2", "2025-1") == 7, "another thesis is passed: E7");
    require(check("THTERM", "TH", "2026-1") == 0, "terminated thesis may be registered again");
    // A thesis F counts in GPA: (4*10 + 8*0) / 12 = 3.33, so lower the bar to 3.00.
    require(check("THFAIL", "TH", "2026-1") == 7, "thesis F pulls GPA to 3.33: E7");
    rules.thesisMinimumGpa = 300;
    require(check("THFAIL", "TH", "2026-1") == 0, "thesis with F may be registered again");
    rules.thesisMinimumGpa = 600;
    require(check("THOK", "P4", "2024-1") == 0, "E7 applies to theses only");
    rules.thesisMinimumCredits = 5;
    require(check("THOK", "TH", "2024-1") == 7, "4 credits below 5: E7");
    rules.thesisMinimumCredits = 4;
    rules.thesisMinimumGpa = 1000;
    require(check("THOK", "TH", "2024-1") == 0, "GPA threshold is inclusive");
    rules.thesisMinimumGpa = 600;

    // E4 is reported before E7 (official sample line 17).
    require(check("NEW", "TH", "2024-1") == 4, "E4 precedes E7");

    // REGISTER maps each decision to its typed exception.
    const std::pair<EligibilityFailure, const char*> mapping[] = {
        {EligibilityFailure::AlreadyPassed, "E_ALREADY_PASSED"},
        {EligibilityFailure::DuplicateRegistration, "E_DUP_REG"},
        {EligibilityFailure::PrerequisiteNotMet, "E_PREREQ"},
        {EligibilityFailure::AntiRequisite, "E_ANTIREQ"},
        {EligibilityFailure::CreditLimitExceeded, "E_CREDIT_LIMIT"},
        {EligibilityFailure::ThesisNotAllowed, "E_THESIS_NOT_ALLOWED"}};
    for (const auto& entry : mapping) {
        const EligibilityFailure failure = entry.first;
        const std::string code = entry.second;
        requireThrows<RegistrationException>(
            [failure] { EligibilityService::throwForFailure(failure); }, code,
            std::string("throwForFailure ") + code);
    }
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
        testEligibility();
        std::cout << "PASS domain model (" << checks << " checks)\n";
        return 0;
    } catch (std::exception& error) {
        std::cerr << "FAIL domain model: " << error.what() << '\n';
        return 1;
    }
}
