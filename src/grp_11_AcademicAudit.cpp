// group-11
#include "grp_11_AcademicAudit.h"
#include "grp_11_Exceptions.h"
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace acaderp {
namespace {

constexpr auto maxCount = std::numeric_limits<std::int64_t>::max();

void addChecked(std::int64_t& total, std::int64_t amount) {
    if (amount > maxCount - total) {
        throw std::overflow_error("Academic audit total exceeds integer range");
    }
    total += amount;
}

template <typename Visit>
void forEachCountingGrade(const Student& student, const CourseCatalogue& catalogue, Visit visit) {
    std::unordered_set<std::string> visited;
    for (const auto& attempt : student.attempts()) {
        if (!attempt.isFinal() || !visited.insert(attempt.courseCode()).second) {
            continue;
        }
        const Attempt* counted = student.countingAttempt(attempt.courseCode());
        if (counted && counted->finalGrade()) {
            visit(*catalogue.at(attempt.courseCode()), *counted->finalGrade());
        }
    }
}

GpaHundredths roundHalfUp(std::int64_t numerator, CreditCount denominator) {
    if (denominator > maxCount / 2 || numerator > (maxCount - denominator) / 200) {
        throw std::overflow_error("GPA rounding exceeds integer range");
    }
    return (200 * numerator + denominator) / (2 * denominator);
}

} // namespace

std::optional<GpaSummary> AcademicAudit::tryGpa(const Student& student,
                                               const CourseCatalogue& catalogue) const {
    GpaSummary result{0, 0, 0};
    forEachCountingGrade(student, catalogue, [&](const Course& course, const Grade& grade) {
        if (course.countsInGpa(grade)) {
            addChecked(result.weightedPoints, course.credits() * grade.points().value());
            addChecked(result.eligibleCredits, course.credits());
        }
    });
    if (result.eligibleCredits == 0) {
        return std::nullopt;
    }
    result.roundedHundredths = roundHalfUp(result.weightedPoints, result.eligibleCredits);
    return result;
}

GpaSummary AcademicAudit::gpa(const Student& student, const CourseCatalogue& catalogue) const {
    const auto result = tryGpa(student, catalogue);
    if (!result) {
        throw NoGpaDataException("No GPA-eligible grades for " + student.roll());
    }
    return *result;
}

CreditCount AcademicAudit::earnedCredits(const Student& student,
                                         const CourseCatalogue& catalogue) const {
    CreditCount credits = 0;
    forEachCountingGrade(student, catalogue, [&](const Course& course, const Grade& grade) {
        if (course.earnsCredits(grade)) {
            addChecked(credits, course.credits());
        }
    });
    return credits;
}

GradeSymbol AcademicAudit::averageGrade(const Student& student,
                                        const CourseCatalogue& catalogue) const {
    const auto rounded = gpa(student, catalogue).roundedHundredths;
    const std::pair<GpaHundredths, GradeSymbol> bands[] = {
        {950, GradeSymbol::A}, {850, GradeSymbol::AMinus}, {750, GradeSymbol::B},
        {650, GradeSymbol::BMinus}, {550, GradeSymbol::C}, {450, GradeSymbol::CMinus},
        {350, GradeSymbol::D}, {100, GradeSymbol::E}
    };
    for (const auto& [lower, symbol] : bands) {
        if (rounded >= lower) {
            return symbol;
        }
    }
    return GradeSymbol::F;
}

} // namespace acaderp
