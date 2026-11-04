// group-11
#ifndef GRP_11_PROGRAM_RULES_H
#define GRP_11_PROGRAM_RULES_H

#include "grp_11_Types.h"

namespace acaderp {

// Configuration value object. Registrar validates a candidate before replacing it.
struct ProgramRules {
    CreditCount totalCredits = 160;
    CreditCount electiveCredits = 24;
    GpaHundredths minimumGpa = 500;
    GradeSymbol thesisMinimumGrade = GradeSymbol::C;
    CreditCount thesisMinimumCredits = 100;
    GpaHundredths thesisMinimumGpa = 600;
    CreditCount maximumTermLoad = 24;
};

} // namespace acaderp

#endif
