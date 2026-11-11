// group-11
#include "grp_11_Attempt.h"
#include "grp_11_Exceptions.h"
#include <utility>

namespace acaderp {

Attempt::Attempt(std::string courseCode, CourseType type, Term term, bool improvement)
    : courseCode_(std::move(courseCode)), type_(type), term_(term), improvement_(improvement) {
    if (type_ == CourseType::Thesis) {
        thesis_.emplace(term_);
    }
}

const std::string& Attempt::courseCode() const noexcept { return courseCode_; }
CourseType Attempt::type() const noexcept { return type_; }
const Term& Attempt::term() const noexcept { return term_; }
bool Attempt::isImprovement() const noexcept { return improvement_; }

bool Attempt::isOpen() const noexcept {
    if (thesis_) {
        const auto state = thesis_->state();
        return state != ThesisState::Final && state != ThesisState::Terminated;
    }
    // Pending (no grade) and I are both open.
    return !regularOrSuFinalGrade_.has_value();
}

bool Attempt::isFinal() const noexcept { return !isOpen(); }

bool Attempt::isFailed() const noexcept {
    if (isOpen()) {
        return false;
    }
    if (thesis_ && thesis_->state() == ThesisState::Terminated) {
        return true;
    }
    return !finalGrade()->isPass();
}

const std::optional<Grade>& Attempt::finalGrade() const noexcept {
    return thesis_ ? thesis_->finalGrade() : regularOrSuFinalGrade_;
}

const std::vector<Grade>& Attempt::gradeHistory() const noexcept { return gradeHistory_; }

const std::optional<ThesisRecord>& Attempt::thesisRecord() const noexcept { return thesis_; }

void Attempt::submitGrade(const Term& term, const Grade& grade) {
    if (thesis_) {
        thesis_->submitProgress(term, grade);
        return;
    }
    // Local invariant guard; Course::validateGrade is the command-level check.
    const auto symbol = grade.symbol();
    const bool letter = grade.points().has_value();
    const bool suSymbol = symbol == GradeSymbol::S || symbol == GradeSymbol::X;
    if ((type_ == CourseType::Regular && suSymbol) || (type_ == CourseType::Su && letter)) {
        throw GradeTypeMismatchException("Grade does not match the attempt's course type");
    }
    if (term != term_) {
        throw NotRegisteredException("No registration for " + courseCode_ + " in " +
                                     term.toString());
    }
    if (regularOrSuFinalGrade_) {
        throw GradeAlreadyFinalException("Final grade already recorded for " + courseCode_);
    }
    // An I may be recorded once and must then be replaced by a final grade.
    if (!grade.isFinal() && !gradeHistory_.empty()) {
        throw GradeAlreadyFinalException("Incomplete already recorded for " + courseCode_);
    }
    gradeHistory_.push_back(grade); // Only throwing step; nothing changed if it throws.
    if (grade.isFinal()) {
        regularOrSuFinalGrade_ = grade;
    }
}

void Attempt::convertThesis(const Grade& grade) {
    if (!thesis_) {
        throw GradeTypeMismatchException("CONVERT applies only to thesis courses");
    }
    thesis_->convert(grade);
}

} // namespace acaderp
