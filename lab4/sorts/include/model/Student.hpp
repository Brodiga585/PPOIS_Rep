#pragma once

#include <iosfwd>
#include <string>

class Student
{
public:
    Student(std::string name, int age);

    const std::string& name() const noexcept;
    int age() const noexcept;

    bool operator==(const Student& other) const;
    bool operator!=(const Student& other) const;
    bool operator<(const Student& other) const;

    friend std::ostream& operator<<(std::ostream& output, const Student& student);

private:
    std::string name_;
    int age_;
};
