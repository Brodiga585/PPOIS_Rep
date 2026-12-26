#include "test_framework.hpp"

#include "model/Student.hpp"

#include <sstream>

TEST_CASE(student_constructor_and_getters)
{
    const Student student("Alice", 20);
    CHECK(student.name() == "Alice");
    CHECK(student.age() == 20);
}

TEST_CASE(student_equality_and_inequality)
{
    const Student a("Alice", 20);
    const Student b("Alice", 20);
    const Student c("Bob", 20);

    CHECK(a == b);
    CHECK(!(a != b));
    CHECK(a != c);
    CHECK(!(a == c));
}

TEST_CASE(student_less_ordering)
{
    const Student a("Alice", 20);
    const Student b("Bob", 18);
    const Student c("Cara", 20);

    CHECK(b < a);
    CHECK(!(a < b));
    CHECK(a < c);
    CHECK(!(c < a));
    CHECK(!(a < a));
}

TEST_CASE(student_stream_output)
{
    std::ostringstream output;
    output << Student("Alice", 20);
    CHECK(output.str() == "Alice (20)");
}
