// group-11
#ifndef GRP_11_COURSE_H
#define GRP_11_COURSE_H

#include "grp_11_Grade.h"
#include "grp_11_Types.h"
#include <optional>
#include <string>
#include <vector>

namespace acaderp {

struct Prerequisite {
    std::string courseCode;
    // Omitted minimum resolves to D for letter courses, S for SU.
    std::optional<GradeSymbol> minimum;
};

struct CourseDefinition {
    std::string code;
    CourseType type;
    CreditCount credits;
    CourseCategory category;
    std::vector<Prerequisite> prerequisites;
    std::vector<std::string> antiRequisites;
};

class Course {
public:
    explicit Course(CourseDefinition definition);
    virtual ~Course() = default;
    const std::string& code() const noexcept;
    CourseType type() const noexcept;
    CreditCount credits() const noexcept;
    CourseCategory category() const noexcept;
    const std::vector<Prerequisite>& prerequisites() const noexcept;
    const std::vector<std::string>& antiRequisites() const noexcept;
    virtual void validateGrade(const Grade& grade, GradeOperation operation) const = 0;
    virtual bool countsInGpa(const Grade& grade) const noexcept = 0;
    virtual bool earnsCredits(const Grade& grade) const noexcept = 0;

private:
    CourseDefinition definition_;
};

class RegularCourse final : public Course {
public:
    explicit RegularCourse(CourseDefinition definition);
    void validateGrade(const Grade& grade, GradeOperation operation) const override;
    bool countsInGpa(const Grade& grade) const noexcept override;
    bool earnsCredits(const Grade& grade) const noexcept override;
};

class SuCourse final : public Course {
public:
    explicit SuCourse(CourseDefinition definition);
    void validateGrade(const Grade& grade, GradeOperation operation) const override;
    bool countsInGpa(const Grade& grade) const noexcept override;
    bool earnsCredits(const Grade& grade) const noexcept override;
};

class ThesisCourse final : public Course {
public:
    explicit ThesisCourse(CourseDefinition definition);
    void validateGrade(const Grade& grade, GradeOperation operation) const override;
    bool countsInGpa(const Grade& grade) const noexcept override;
    bool earnsCredits(const Grade& grade) const noexcept override;
};

} // namespace acaderp

#endif
