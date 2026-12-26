#include "model/Student.hpp"

#include <ostream>
#include <tuple>
#include <utility>

Student::Student(std::string name, int age) : name_(std::move(name)), age_(age)
{
}

const std::string& Student::name() const noexcept
{
    return name_;
}

int Student::age() const noexcept
{
    return age_;
}

bool Student::operator==(const Student& other) const
{
    return name_ == other.name_ && age_ == other.age_;
}

bool Student::operator!=(const Student& other) const
{
    return !(*this == other);
}

bool Student::operator<(const Student& other) const
{
    return std::tie(age_, name_) < std::tie(other.age_, other.name_);
}

std::ostream& operator<<(std::ostream& output, const Student& student)
{
    return output << student.name_ << " (" << student.age_ << ')';
}
