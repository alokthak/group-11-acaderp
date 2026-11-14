// group-11
#include "grp_11_Registrar.h"
#include "grp_11_Exceptions.h"
#include "grp_11_SnapshotStore.h"
#include <charconv>
#include <memory>
#include <string_view>
#include <unordered_set>

namespace acaderp {
namespace {

template <typename Map, typename Error>
decltype(auto) findEntity(Map& entities, const std::string& key, Error error) {
    const auto found = entities.find(key);
    if (found == entities.end()) {
        throw error(key);
    }
    return (found->second);
}

const auto unknownStudent = [](const std::string& roll) {
    return UnknownStudentException("Unknown student " + roll);
};

const auto unknownCourse = [](const std::string& code) {
    return UnknownCourseException("Unknown course " + code);
};

CreditCount parseCredits(std::string_view text, const std::string& key) {
    if (!text.empty() && text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() < '0' || text.front() > '9') {
            throw ParseException("Invalid integer for " + key);
        }
    }
    CreditCount value = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || value < 0) {
        throw ParseException("Expected a nonnegative integer for " + key);
    }
    return value;
}

GpaHundredths parseThreshold(std::string_view text, const std::string& key) {
    const auto dot = text.find('.');
    if ((dot != 1 && dot != 2) || text.size() != dot + 3) {
        throw ParseException("Expected two GPA decimal places for " + key);
    }
    GpaHundredths hundredths = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i == dot) {
            continue;
        }
        const char digit = text[i];
        if (digit < '0' || digit > '9') {
            throw ParseException("Invalid GPA for " + key);
        }
        hundredths = hundredths * 10 + (digit - '0');
    }
    if (hundredths > 1000) {
        throw ParseException("GPA threshold exceeds 10.00 for " + key);
    }
    return hundredths;
}

GradeSymbol parseThesisMinimum(const std::string& value) {
    try {
        const Grade grade = Grade::fromSymbol(value);
        if (grade.points()) {
            return grade.symbol();
        }
    } catch (const InvalidGradeSymbolException&) {
        // PROGRAM reports malformed options as E_PARSE.
    }
    throw ParseException("thesis_min_grade requires a letter grade");
}

std::unique_ptr<Course> makeCourse(const CourseDefinition& definition) {
    switch (definition.type) {
    case CourseType::Regular: return std::make_unique<RegularCourse>(definition);
    case CourseType::Su: return std::make_unique<SuCourse>(definition);
    case CourseType::Thesis: return std::make_unique<ThesisCourse>(definition);
    }
    throw InvalidCourseException("Invalid course type for " + definition.code);
}

void validatePrerequisite(const Prerequisite& requirement, const std::string& courseCode,
                          const CourseCatalogue& catalogue) {
    const auto existing = catalogue.find(requirement.courseCode);
    if (requirement.courseCode == courseCode || existing == catalogue.end()) {
        throw InvalidCourseException("Invalid prerequisite " + requirement.courseCode +
                                     " for " + courseCode);
    }
    if (!requirement.minimum) {
        return;
    }
    const GradeSymbol minimum = *requirement.minimum;
    const bool valid = existing->second->type() == CourseType::Su
                           ? minimum == GradeSymbol::S
                           : minimum != GradeSymbol::S && minimum != GradeSymbol::X &&
                                 minimum != GradeSymbol::I;
    if (!valid) {
        throw InvalidCourseException("Invalid minimum grade for " + requirement.courseCode);
    }
}

Attempt* findAttempt(std::vector<Attempt>& attempts, const std::string& courseCode,
                     CourseType type, const Term* term) {
    Attempt* chosen = nullptr;
    for (Attempt& attempt : attempts) {
        if (attempt.courseCode() != courseCode) {
            continue;
        }
        if (type == CourseType::Thesis) {
            if ((!term || !(*term < attempt.term())) &&
                (!chosen || !(attempt.term() < chosen->term()))) {
                chosen = &attempt;
            }
        } else if (term && attempt.term() == *term) {
            chosen = &attempt;
        }
    }
    return chosen;
}

} // namespace

void Registrar::configureProgram(const std::vector<std::pair<std::string, std::string>>& options) {
    if (!catalogue_.empty()) {
        throw ParseException("PROGRAM must appear before any COURSE");
    }
    if (options.empty()) {
        throw ParseException("PROGRAM requires at least one option");
    }
    ProgramRules candidate = rules_;
    std::unordered_set<std::string> seen;
    for (const auto& [key, value] : options) {
        if (!seen.insert(key).second) {
            throw ParseException("Duplicate PROGRAM key " + key);
        }
        if (key == "total") {
            candidate.totalCredits = parseCredits(value, key);
        } else if (key == "elective") {
            candidate.electiveCredits = parseCredits(value, key);
        } else if (key == "mingpa") {
            candidate.minimumGpa = parseThreshold(value, key);
        } else if (key == "thesis_min_grade") {
            candidate.thesisMinimumGrade = parseThesisMinimum(value);
        } else if (key == "thesis_min_credits") {
            candidate.thesisMinimumCredits = parseCredits(value, key);
        } else if (key == "thesis_min_gpa") {
            candidate.thesisMinimumGpa = parseThreshold(value, key);
        } else if (key == "maxload") {
            candidate.maximumTermLoad = parseCredits(value, key);
        } else {
            throw ParseException("Unknown PROGRAM key " + key);
        }
    }
    rules_ = candidate;
}

void Registrar::addCourse(const CourseDefinition& definition) {
    if (catalogue_.count(definition.code) != 0) {
        throw DuplicateEntityException("Duplicate course " + definition.code);
    }
    auto course = makeCourse(definition);
    for (const auto& requirement : course->prerequisites()) {
        validatePrerequisite(requirement, definition.code, catalogue_);
    }
    catalogue_.emplace(definition.code, std::move(course));
}

void Registrar::addStudent(const std::string& roll, const std::string& name) {
    if (!students_.try_emplace(roll, roll, name).second) {
        throw DuplicateEntityException("Duplicate student " + roll);
    }
}

void Registrar::registerCourse(const std::string& roll, const std::string& courseCode,
                               const Term& term) {
    const auto decision = eligible(roll, courseCode, term);
    if (decision.failure) {
        EligibilityService::throwForFailure(*decision.failure);
    }
    const auto type = catalogue_.at(courseCode)->type();
    students_.at(roll).addAttempt(Attempt(courseCode, type, term, decision.improvement));
}

void Registrar::submitGrade(const std::string& roll, const std::string& courseCode,
                            const Term& term, const std::string& symbol) {
    Student& student = findEntity(students_, roll, unknownStudent);
    const auto& course = *findEntity(catalogue_, courseCode, unknownCourse);
    const auto grade = Grade::fromSymbol(symbol);
    course.validateGrade(grade, GradeOperation::Submission);
    Attempt* attempt = findAttempt(student.attempts_, courseCode, course.type(), &term);
    if (!attempt) {
        if (course.type() == CourseType::Thesis &&
            findAttempt(student.attempts_, courseCode, course.type(), nullptr)) {
            throw InvalidThesisTransitionException("Progress term precedes thesis registration");
        }
        throw NotRegisteredException("No registration for " + courseCode + " in " +
                                     term.toString());
    }
    attempt->submitGrade(term, grade);
}

void Registrar::convertThesis(const std::string& roll, const std::string& courseCode,
                              const std::string& symbol) {
    Student& student = findEntity(students_, roll, unknownStudent);
    const auto& course = *findEntity(catalogue_, courseCode, unknownCourse);
    const auto grade = Grade::fromSymbol(symbol);
    course.validateGrade(grade, GradeOperation::Conversion);
    Attempt* attempt = findAttempt(student.attempts_, courseCode, course.type(), nullptr);
    if (!attempt) {
        throw NotRegisteredException("No thesis registration for " + courseCode);
    }
    attempt->convertThesis(grade);
}

GpaSummary Registrar::gpa(const std::string& roll) const {
    return audit_.gpa(findEntity(students_, roll, unknownStudent), catalogue_);
}

GradeSymbol Registrar::averageGrade(const std::string& roll) const {
    return audit_.averageGrade(findEntity(students_, roll, unknownStudent), catalogue_);
}

EligibilityDecision Registrar::eligible(const std::string& roll, const std::string& courseCode,
                                        const Term& term) const {
    return eligibility_.evaluate(roll, courseCode, term, students_, catalogue_, rules_, audit_);
}

GraduationResult Registrar::graduation(const std::string& roll) const {
    return audit_.graduation(findEntity(students_, roll, unknownStudent), catalogue_, rules_);
}

void Registrar::save(const std::string& path) const { SnapshotStore::save(*this, path); }

void Registrar::load(const std::string& path) { SnapshotStore::load(*this, path); }

std::vector<std::string> Registrar::transcript(const std::string& roll) const {
    return audit_.transcript(findEntity(students_, roll, unknownStudent), catalogue_);
}

} // namespace acaderp
