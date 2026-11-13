// group-11
#include "grp_11_EligibilityService.h"
#include "grp_11_Course.h"
#include "grp_11_Exceptions.h"
#include <limits>
#include <stdexcept>

namespace acaderp {
namespace {

// "Passed" always means the counting attempt (D03/D14) holds a passing final
// grade. A terminated thesis has no grade, so it is never passed.
bool isPassed(const Student& student, const std::string& courseCode) {
    const Attempt* counting = student.countingAttempt(courseCode);
    return counting && counting->finalGrade() && counting->finalGrade()->isPass();
}

// Improvement: once per course, regular courses only, counting grade C- or D.
bool improvementApplies(const Student& student, const Course& course) {
    if (course.type() != CourseType::Regular || student.hasUsedImprovement(course.code())) {
        return false;
    }
    const Attempt* counting = student.countingAttempt(course.code());
    if (!counting || !counting->finalGrade()) {
        return false;
    }
    const GradeSymbol symbol = counting->finalGrade()->symbol();
    return symbol == GradeSymbol::CMinus || symbol == GradeSymbol::D;
}

bool hasOpenAttempt(const Student& student, const std::string& courseCode) {
    for (const auto& attempt : student.attempts()) {
        if (attempt.courseCode() == courseCode && attempt.isOpen()) {
            return true;
        }
    }
    return false;
}

// Letter symbols are declared from A down to F, so a lower enumerator is a
// higher grade. The prerequisite must also be passed, whatever the minimum.
bool meetsMinimum(const Grade& grade, CourseType prerequisiteType,
                  const std::optional<GradeSymbol>& minimum) {
    if (prerequisiteType == CourseType::Su) {
        return grade.symbol() == GradeSymbol::S;
    }
    if (!grade.points() || !grade.isPass()) {
        return false;
    }
    const GradeSymbol required = minimum.value_or(GradeSymbol::D);
    return static_cast<int>(grade.symbol()) <= static_cast<int>(required);
}

bool prerequisitesMet(const Student& student, const Course& course,
                      const CourseCatalogue& catalogue) {
    for (const auto& requirement : course.prerequisites()) {
        const Attempt* counting = student.countingAttempt(requirement.courseCode);
        const auto prerequisite = catalogue.find(requirement.courseCode);
        if (!counting || !counting->finalGrade() || prerequisite == catalogue.end() ||
            !meetsMinimum(*counting->finalGrade(), prerequisite->second->type(),
                          requirement.minimum)) {
            return false;
        }
    }
    return true;
}

bool antiRequisitePassed(const Student& student, const Course& course) {
    for (const auto& code : course.antiRequisites()) {
        if (isPassed(student, code)) {
            return true;
        }
    }
    return false;
}

void addChecked(CreditCount& total, CreditCount amount) {
    if (amount > std::numeric_limits<CreditCount>::max() - total) {
        throw std::overflow_error("Term credit load exceeds integer range");
    }
    total += amount;
}

// Every registration in the term counts, whatever its grade. A thesis attempt's
// term is its start term, so it counts there and nowhere else.
bool withinTermLoad(const Student& student, const Course& course, const Term& term,
                    const CourseCatalogue& catalogue, const ProgramRules& rules) {
    CreditCount load = 0;
    for (const auto& attempt : student.attempts()) {
        if (attempt.term() == term) {
            addChecked(load, catalogue.at(attempt.courseCode())->credits());
        }
    }
    addChecked(load, course.credits());
    return load <= rules.maximumTermLoad;
}

bool thesisAllowed(const Student& student, const CourseCatalogue& catalogue,
                   const ProgramRules& rules, const AcademicAudit& audit) {
    if (audit.earnedCredits(student, catalogue) < rules.thesisMinimumCredits) {
        return false;
    }
    const auto gpa = audit.tryGpa(student, catalogue);
    if (!gpa || gpa->roundedHundredths < rules.thesisMinimumGpa) {
        return false;
    }
    for (const auto& attempt : student.attempts()) {
        if (attempt.type() != CourseType::Thesis) {
            continue;
        }
        const bool passed = attempt.finalGrade() && attempt.finalGrade()->isPass();
        if (attempt.isOpen() || passed) {
            return false;
        }
    }
    return true;
}

} // namespace

EligibilityDecision EligibilityService::evaluate(
    const std::string& roll, const std::string& courseCode, const Term& term,
    const std::unordered_map<std::string, Student>& students,
    const CourseCatalogue& catalogue, const ProgramRules& rules,
    const AcademicAudit& audit) const {
    // E1: the student is checked before the course.
    const auto studentEntry = students.find(roll);
    if (studentEntry == students.end()) {
        throw UnknownStudentException("Unknown student " + roll);
    }
    const auto courseEntry = catalogue.find(courseCode);
    if (courseEntry == catalogue.end()) {
        throw UnknownCourseException("Unknown course " + courseCode);
    }
    const Student& student = studentEntry->second;
    const Course& course = *courseEntry->second;

    EligibilityDecision decision;
    if (isPassed(student, courseCode)) {
        if (!improvementApplies(student, course)) {
            decision.failure = EligibilityFailure::AlreadyPassed;
            return decision;
        }
        decision.improvement = true;
    }
    if (hasOpenAttempt(student, courseCode)) {
        decision.failure = EligibilityFailure::DuplicateRegistration;
    } else if (!prerequisitesMet(student, course, catalogue)) {
        decision.failure = EligibilityFailure::PrerequisiteNotMet;
    } else if (antiRequisitePassed(student, course)) {
        decision.failure = EligibilityFailure::AntiRequisite;
    } else if (!withinTermLoad(student, course, term, catalogue, rules)) {
        decision.failure = EligibilityFailure::CreditLimitExceeded;
    } else if (course.type() == CourseType::Thesis &&
               !thesisAllowed(student, catalogue, rules, audit)) {
        decision.failure = EligibilityFailure::ThesisNotAllowed;
    }
    if (decision.failure) {
        decision.improvement = false;
    }
    return decision;
}

void EligibilityService::throwForFailure(EligibilityFailure failure) {
    switch (failure) {
    case EligibilityFailure::AlreadyPassed:
        throw AlreadyPassedException("Course already passed (E2)");
    case EligibilityFailure::DuplicateRegistration:
        throw DuplicateRegistrationException("Open registration exists (E3)");
    case EligibilityFailure::PrerequisiteNotMet:
        throw PrerequisiteNotMetException("Prerequisite not met (E4)");
    case EligibilityFailure::AntiRequisite:
        throw AntiRequisiteException("Anti-requisite already passed (E5)");
    case EligibilityFailure::CreditLimitExceeded:
        throw CreditLimitExceededException("Term credit limit exceeded (E6)");
    case EligibilityFailure::ThesisNotAllowed:
        throw ThesisNotAllowedException("Thesis requirements not met (E7)");
    }
    throw std::logic_error("Unknown eligibility failure");
}

} // namespace acaderp
