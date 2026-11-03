// group-11
#ifndef GRP_11_TYPES_H
#define GRP_11_TYPES_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace acaderp {

enum class CourseType { Regular, Su, Thesis };
enum class CourseCategory { Core, Elective, MandatorySu, Open };
enum class GradeSymbol { A, AMinus, B, BMinus, C, CMinus, D, E, F, S, X, I };
enum class GradeOperation { Submission, Conversion };
enum class ThesisState { Registered, InProgress, AtRisk, Terminated, Final };

// GPA thresholds and rounded results use integer hundredths throughout.
using CreditCount = std::int64_t;
using GpaHundredths = std::int64_t;

class Course;
using CourseCatalogue = std::unordered_map<std::string, std::unique_ptr<Course>>;

} // namespace acaderp

#endif
