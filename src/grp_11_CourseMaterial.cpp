// group-11
#include "grp_11_CourseMaterial.h"
#include <utility>

namespace acaderp {

BasicCourseMaterial::BasicCourseMaterial(std::string syllabus)
    : syllabus_(std::move(syllabus)) {}

// Members are held by value, so the implicit copy constructor copies every
// string and vector. The clone shares no storage with the original, and a new
// instructor can edit it without affecting the source course's materials.
std::unique_ptr<CourseMaterial> BasicCourseMaterial::clone() const {
    return std::make_unique<BasicCourseMaterial>(*this);
}

const std::string& BasicCourseMaterial::syllabus() const noexcept { return syllabus_; }

const std::vector<std::string>& BasicCourseMaterial::lectureNotes() const noexcept {
    return lectureNotes_;
}

const std::vector<std::string>& BasicCourseMaterial::assignments() const noexcept {
    return assignments_;
}

void BasicCourseMaterial::setSyllabus(std::string syllabus) { syllabus_ = std::move(syllabus); }

void BasicCourseMaterial::addLectureNote(std::string note) {
    lectureNotes_.push_back(std::move(note));
}

void BasicCourseMaterial::addAssignment(std::string assignment) {
    assignments_.push_back(std::move(assignment));
}

} // namespace acaderp
