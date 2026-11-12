// group-11
#include "grp_11_Course.h"
#include "grp_11_Exceptions.h"
#include <string>
#include <utility>

namespace acaderp {

namespace {

constexpr CreditCount kMaxCredits = 24;

bool isLetter(const Grade& grade) noexcept { return grade.points().has_value(); }

std::string describe(const Grade& grade, const std::string& code) {
    return "Grade " + std::string(grade.text()) + " is not valid for course " + code;
}

// Shared definition checks; each subclass adds its own type-specific limits.
CourseDefinition checkedDefinition(CourseDefinition definition, CreditCount minCredits) {
    if (definition.credits < minCredits || definition.credits > kMaxCredits) {
        throw InvalidCourseException("Course " + definition.code + " has invalid credits");
    }
    if (definition.category == CourseCategory::MandatorySu &&
        definition.type != CourseType::Su) {
        throw InvalidCourseException("MANDATORY_SU is only valid for SU course " +
                                     definition.code);
    }
    return definition;
}

CourseDefinition withType(CourseDefinition definition, CourseType type) {
    definition.type = type;
    return definition;
}

} // namespace

Course::Course(CourseDefinition definition) : definition_(std::move(definition)) {}

const std::string& Course::code() const noexcept { return definition_.code; }
CourseType Course::type() const noexcept { return definition_.type; }
CreditCount Course::credits() const noexcept { return definition_.credits; }
CourseCategory Course::category() const noexcept { return definition_.category; }

const std::vector<Prerequisite>& Course::prerequisites() const noexcept {
    return definition_.prerequisites;
}

const std::vector<std::string>& Course::antiRequisites() const noexcept {
    return definition_.antiRequisites;
}

// Regular: letters A..F, or I as a temporary submission. Never S/X; never CONVERT.
RegularCourse::RegularCourse(CourseDefinition definition)
    : Course(checkedDefinition(withType(std::move(definition), CourseType::Regular), 1)) {}

void RegularCourse::validateGrade(const Grade& grade, GradeOperation operation) const {
    const bool ok = operation == GradeOperation::Submission &&
                    (isLetter(grade) || grade.symbol() == GradeSymbol::I);
    if (!ok) {
        throw GradeTypeMismatchException(describe(grade, code()));
    }
}

bool RegularCourse::countsInGpa(const Grade& grade) const noexcept { return isLetter(grade); }

bool RegularCourse::earnsCredits(const Grade& grade) const noexcept {
    return isLetter(grade) && grade.isPass();
}

// SU: S, X or I submissions only; credits may be zero.
SuCourse::SuCourse(CourseDefinition definition)
    : Course(checkedDefinition(withType(std::move(definition), CourseType::Su), 0)) {}

void SuCourse::validateGrade(const Grade& grade, GradeOperation operation) const {
    const auto symbol = grade.symbol();
    const bool ok = operation == GradeOperation::Submission &&
                    (symbol == GradeSymbol::S || symbol == GradeSymbol::X ||
                     symbol == GradeSymbol::I);
    if (!ok) {
        throw GradeTypeMismatchException(describe(grade, code()));
    }
}

bool SuCourse::countsInGpa(const Grade&) const noexcept { return false; }

bool SuCourse::earnsCredits(const Grade& grade) const noexcept {
    return grade.symbol() == GradeSymbol::S;
}

// Thesis: GRADE takes S/X progress; CONVERT takes a final letter.
ThesisCourse::ThesisCourse(CourseDefinition definition)
    : Course(checkedDefinition(withType(std::move(definition), CourseType::Thesis), 1)) {}

void ThesisCourse::validateGrade(const Grade& grade, GradeOperation operation) const {
    const auto symbol = grade.symbol();
    const bool ok = operation == GradeOperation::Submission
                        ? (symbol == GradeSymbol::S || symbol == GradeSymbol::X)
                        : isLetter(grade);
    if (!ok) {
        throw GradeTypeMismatchException(describe(grade, code()));
    }
}

// Only a converted final letter reaches these queries; progress S/X never do.
bool ThesisCourse::countsInGpa(const Grade& grade) const noexcept { return isLetter(grade); }

bool ThesisCourse::earnsCredits(const Grade& grade) const noexcept {
    return isLetter(grade) && grade.isPass();
}

} // namespace acaderp
