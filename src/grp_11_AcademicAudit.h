// group-11
#ifndef GRP_11_ACADEMIC_AUDIT_H
#define GRP_11_ACADEMIC_AUDIT_H

#include "grp_11_Course.h"
#include "grp_11_ProgramRules.h"
#include "grp_11_Student.h"
#include "grp_11_Types.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace acaderp {

struct GpaSummary {
    std::int64_t weightedPoints;
    CreditCount eligibleCredits;
    GpaHundredths roundedHundredths;
};

enum class GraduationRule { R1 = 1, R2, R3, R4, R5, R6, R7 };

struct GraduationResult {
    // Empty means graduated; otherwise ordered R1 through R7.
    std::vector<GraduationRule> failures;
};

class AcademicAudit {
public:
    // No eligible grades => nullopt. Use for E7 and R6 without catching errors.
    std::optional<GpaSummary> tryGpa(const Student& student,
                                   const CourseCatalogue& catalogue) const;
    // GPA and AVG commands use the throwing form.
    GpaSummary gpa(const Student& student, const CourseCatalogue& catalogue) const;
    CreditCount earnedCredits(const Student& student,
                             const CourseCatalogue& catalogue) const;
    GradeSymbol averageGrade(const Student& student,
                             const CourseCatalogue& catalogue) const;
    GraduationResult graduation(const Student& student,
                                const CourseCatalogue& catalogue,
                                const ProgramRules& rules) const;
    std::vector<std::string> transcript(const Student& student,
                                        const CourseCatalogue& catalogue) const;
};

} // namespace acaderp

#endif
