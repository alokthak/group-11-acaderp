// group-11
#include "grp_11_AcademicAudit.h"
#include "grp_11_Attempt.h"
#include "grp_11_Command.h"
#include "grp_11_CommandParser.h"
#include "grp_11_Course.h"
#include "grp_11_CourseMaterial.h"
#include "grp_11_EligibilityService.h"
#include "grp_11_Exceptions.h"
#include "grp_11_Grade.h"
#include "grp_11_ProgramRules.h"
#include "grp_11_Registrar.h"
#include "grp_11_Student.h"
#include "grp_11_Term.h"
#include "grp_11_ThesisRecord.h"
#include "grp_11_Types.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {

using namespace acaderp;

static_assert(std::is_abstract<Course>::value, "Course must remain abstract");
static_assert(std::has_virtual_destructor<Course>::value, "Course must destroy polymorphically");
static_assert(std::is_base_of<Course, RegularCourse>::value, "Regular course hierarchy");
static_assert(std::is_base_of<Course, SuCourse>::value, "SU course hierarchy");
static_assert(std::is_base_of<Course, ThesisCourse>::value, "Thesis course hierarchy");
static_assert(std::is_abstract<CourseMaterial>::value, "CourseMaterial must remain abstract");
static_assert(std::has_virtual_destructor<CourseMaterial>::value, "Materials need a virtual destructor");
static_assert(std::is_same<decltype(std::declval<const CourseMaterial&>().clone()),
                           std::unique_ptr<CourseMaterial>>::value, "clone ownership contract");
static_assert(!std::is_default_constructible<Grade>::value, "No unvalidated default grades");
static_assert(std::is_same<decltype(std::declval<const Student&>().countingAttempt(
                               std::declval<const std::string&>())), const Attempt*>::value,
              "Counting-attempt view must be const");
static_assert(std::is_integral<GpaHundredths>::value, "GPA path uses integer hundredths");
// Eleven required command types plus the bonus SAVE and LOAD.
static_assert(std::variant_size<Command>::value == 14, "Eleven required plus three bonus command types");

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Error, typename Family>
void verifyError(const char* code) {
    static_assert(std::is_base_of<Family, Error>::value, "Wrong exception family");
    static_assert(std::is_base_of<std::runtime_error, Error>::value, "Not a runtime_error");
    try {
        throw Error("diagnostic preserved");
    } catch (ErpException& error) {
        require(error.code() == code, "Incorrect fixed error code");
        require(std::string(error.what()) == "diagnostic preserved", "Lost diagnostic");
        return;
    }
    throw std::runtime_error("Typed error was not caught by the common boundary");
}

void verifyDefaults() {
    const ProgramRules rules;
    require(rules.totalCredits == 160 && rules.electiveCredits == 24,
            "Incorrect credit defaults");
    require(rules.minimumGpa == 500 && rules.thesisMinimumGpa == 600,
            "Incorrect integer GPA defaults");
    require(rules.thesisMinimumGrade == GradeSymbol::C &&
                rules.thesisMinimumCredits == 100 && rules.maximumTermLoad == 24,
            "Incorrect thesis/load defaults");
}

void verifyTerms() {
    const auto first = Term::parse("2024-1");
    const auto second = Term::parse("2024-2");
    const auto nextYear = Term::parse("2025-1");
    require(first.year() == 2024 && first.session() == 1, "Incorrect term fields");
    require(first.toString() == "2024-1", "Term round-trip failed");
    require(first == Term::parse("2024-1") && first != second, "Term equality failed");
    require(first < second && second < nextYear && !(nextYear < first),
            "Academic term ordering failed");
    require(Term::parse("0000-3").toString() == "0000-3", "Four-digit year preservation");
    for (const auto* invalid : {"2024-0", "2024-4", "24-1", "2024-12", "2O24-1",
                                "2024_1", "2024-1extra", " 2024-1", "2024-1\r"}) {
        bool rejected = false;
        try {
            static_cast<void>(Term::parse(invalid));
        } catch (ParseException& error) {
            rejected = error.code() == "E_PARSE";
        }
        require(rejected, "Invalid term was accepted or had the wrong code");
    }
}

} // namespace

int main() {
    try {
        verifyDefaults();
        verifyTerms();
        verifyError<ParseException, InputException>("E_PARSE");
        verifyError<DuplicateEntityException, EntityException>("E_DUPLICATE");
        verifyError<UnknownStudentException, EntityException>("E_UNKNOWN_STUDENT");
        verifyError<UnknownCourseException, EntityException>("E_UNKNOWN_COURSE");
        verifyError<InvalidCourseException, EntityException>("E_COURSE_DEF");
        verifyError<InvalidGradeSymbolException, GradeException>("E_GRADE_SYMBOL");
        verifyError<GradeTypeMismatchException, GradeException>("E_GRADE_TYPE");
        verifyError<NotRegisteredException, GradeException>("E_NOT_REGISTERED");
        verifyError<GradeAlreadyFinalException, GradeException>("E_GRADE_FINAL");
        verifyError<InvalidThesisTransitionException, GradeException>("E_THESIS_TRANSITION");
        verifyError<ThesisTerminatedException, GradeException>("E_THESIS_TERMINATED");
        verifyError<AlreadyPassedException, RegistrationException>("E_ALREADY_PASSED");
        verifyError<DuplicateRegistrationException, RegistrationException>("E_DUP_REG");
        verifyError<PrerequisiteNotMetException, RegistrationException>("E_PREREQ");
        verifyError<AntiRequisiteException, RegistrationException>("E_ANTIREQ");
        verifyError<CreditLimitExceededException, RegistrationException>("E_CREDIT_LIMIT");
        verifyError<ThesisNotAllowedException, RegistrationException>("E_THESIS_NOT_ALLOWED");
        verifyError<NoGpaDataException, ComputationException>("E_NO_GPA");
        verifyError<SnapshotFileException, PersistenceException>("E_FILE");
        verifyError<SnapshotFormatException, PersistenceException>("E_SNAPSHOT");
        std::cout << "PASS framework contracts (18 typed errors + 2 bonus, defaults, terms, interfaces)\n";
        return 0;
    } catch (std::exception& error) {
        std::cerr << "FAIL framework contracts: " << error.what() << '\n';
        return 1;
    }
}
