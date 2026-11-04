// group-11
#ifndef GRP_11_ELIGIBILITY_SERVICE_H
#define GRP_11_ELIGIBILITY_SERVICE_H

#include "grp_11_AcademicAudit.h"
#include "grp_11_ProgramRules.h"
#include "grp_11_Student.h"
#include "grp_11_Term.h"
#include "grp_11_Types.h"
#include <optional>
#include <string>
#include <unordered_map>

namespace acaderp {

enum class EligibilityFailure {
    AlreadyPassed = 2,
    DuplicateRegistration = 3,
    PrerequisiteNotMet = 4,
    AntiRequisite = 5,
    CreditLimitExceeded = 6,
    ThesisNotAllowed = 7
};

struct EligibilityDecision {
    // nullopt means eligible. Unknown entities (E1) throw instead.
    std::optional<EligibilityFailure> failure;
    bool improvement = false;
};

class EligibilityService {
public:
    EligibilityDecision evaluate(const std::string& roll,
                                 const std::string& courseCode,
                                 const Term& term,
                                 const std::unordered_map<std::string, Student>& students,
                                 const CourseCatalogue& catalogue,
                                 const ProgramRules& rules,
                                 const AcademicAudit& audit) const;
    // Called only by REGISTER for a failed E2-E7 decision.
    [[noreturn]] static void throwForFailure(EligibilityFailure failure);
};

} // namespace acaderp

#endif
