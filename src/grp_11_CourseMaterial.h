// group-11
#ifndef GRP_11_COURSE_MATERIAL_H
#define GRP_11_COURSE_MATERIAL_H

#include <memory>
#include <string>
#include <vector>

namespace acaderp {

class CourseMaterial {
public:
    virtual ~CourseMaterial() = default;
    virtual std::unique_ptr<CourseMaterial> clone() const = 0;
    virtual const std::string& syllabus() const noexcept = 0;
    virtual const std::vector<std::string>& lectureNotes() const noexcept = 0;
    virtual const std::vector<std::string>& assignments() const noexcept = 0;
    virtual void setSyllabus(std::string syllabus) = 0;
    virtual void addLectureNote(std::string note) = 0;
    virtual void addAssignment(std::string assignment) = 0;
};

class BasicCourseMaterial final : public CourseMaterial {
public:
    explicit BasicCourseMaterial(std::string syllabus);
    std::unique_ptr<CourseMaterial> clone() const override;
    const std::string& syllabus() const noexcept override;
    const std::vector<std::string>& lectureNotes() const noexcept override;
    const std::vector<std::string>& assignments() const noexcept override;
    void setSyllabus(std::string syllabus) override;
    void addLectureNote(std::string note) override;
    void addAssignment(std::string assignment) override;

private:
    std::string syllabus_;
    std::vector<std::string> lectureNotes_;
    std::vector<std::string> assignments_;
};

} // namespace acaderp

#endif
