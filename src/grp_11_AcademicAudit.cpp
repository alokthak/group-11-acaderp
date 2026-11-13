// group-11
#include "grp_11_AcademicAudit.h"
#include "grp_11_Exceptions.h"
#include <algorithm>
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

GraduationResult AcademicAudit::graduation(const Student& student,
                                           const CourseCatalogue& catalogue,
                                           const ProgramRules& rules) const {
    CreditCount total = 0;
    CreditCount elective = 0;
    bool thesisMeetsMinimum = false;
    // GradeSymbol orders the letter grades from A through F.
    forEachCountingGrade(student, catalogue, [&](const Course& course, const Grade& grade) {
        if (course.earnsCredits(grade)) {
            addChecked(total, course.credits());
            if (course.category() == CourseCategory::Elective) {
                addChecked(elective, course.credits());
            }
        }
        if (course.type() == CourseType::Thesis && grade.points() &&
            grade.symbol() <= rules.thesisMinimumGrade) {
            thesisMeetsMinimum = true;
        }
    });

    bool coreComplete = true;
    bool mandatorySuComplete = true;
    for (const auto& [code, course] : catalogue) {
        const auto category = course->category();
        if (category != CourseCategory::Core && category != CourseCategory::MandatorySu) {
            continue;
        }
        const Attempt* attempt = student.countingAttempt(code);
        const Grade* grade = attempt && attempt->finalGrade() ? &*attempt->finalGrade() : nullptr;
        if (category == CourseCategory::Core) {
            coreComplete = coreComplete && grade && grade->isPass();
        } else {
            mandatorySuComplete = mandatorySuComplete && grade && grade->symbol() == GradeSymbol::S;
        }
    }

    const auto gpa = tryGpa(student, catalogue);
    const bool hasOpenNonThesis = std::any_of(
        student.attempts().begin(), student.attempts().end(), [](const Attempt& attempt) {
            return attempt.type() != CourseType::Thesis && attempt.isOpen();
        });
    GraduationResult result;
    if (total < rules.totalCredits) result.failures.push_back(GraduationRule::R1);
    if (!coreComplete) result.failures.push_back(GraduationRule::R2);
    if (elective < rules.electiveCredits) result.failures.push_back(GraduationRule::R3);
    if (!mandatorySuComplete) result.failures.push_back(GraduationRule::R4);
    if (!thesisMeetsMinimum) result.failures.push_back(GraduationRule::R5);
    if (!gpa || gpa->roundedHundredths < rules.minimumGpa) result.failures.push_back(GraduationRule::R6);
    if (hasOpenNonThesis) result.failures.push_back(GraduationRule::R7);
    return result;
}

std::vector<std::string> AcademicAudit::transcript(const Student& student,
                                                   const CourseCatalogue&) const {
    std::vector<const Attempt*> attempts;
    for (const auto& attempt : student.attempts()) {
        attempts.push_back(&attempt);
    }
    std::stable_sort(attempts.begin(), attempts.end(), [](const Attempt* a, const Attempt* b) {
        if (a->term() != b->term()) {
            return a->term() < b->term();
        }
        return a->courseCode() < b->courseCode();
    });

    std::vector<std::string> entries;
    for (const Attempt* attempt : attempts) {
        std::string status = "PENDING";
        if (attempt->finalGrade()) {
            status = attempt->finalGrade()->text();
        } else if (const auto& thesis = attempt->thesisRecord()) {
            switch (thesis->state()) {
            case ThesisState::Registered: status = "REGISTERED"; break;
            case ThesisState::InProgress: status = "IN_PROGRESS"; break;
            case ThesisState::AtRisk: status = "AT_RISK"; break;
            case ThesisState::Terminated: status = "TERMINATED"; break;
            case ThesisState::Final: throw std::logic_error("Final thesis has no grade");
            }
        } else if (!attempt->gradeHistory().empty()) {
            status = attempt->gradeHistory().back().text();
        }
        entries.push_back(attempt->term().toString() + " " + attempt->courseCode() + " " + status);
    }
    return entries;
}

} // namespace acaderp
