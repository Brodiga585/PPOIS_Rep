#ifndef PIZZERIA_TEST_FRAMEWORK_HPP
#define PIZZERIA_TEST_FRAMEWORK_HPP

#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace test_framework {

struct TestCase {
    const char* name;
    void (*function)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, void (*function)()) {
        registry().push_back({name, function});
    }
};

inline std::string location(const char* file, int line) {
    std::ostringstream output;
    output << file << ':' << line;
    return output.str();
}

}  // namespace test_framework

#define TEST_CASE(name)                                                       \
    static void name();                                                       \
    static ::test_framework::Registrar test_registrar_##name(#name, name);    \
    static void name()

#define CHECK(condition)                                                      \
    do {                                                                      \
        if (!(condition)) {                                                   \
            throw std::runtime_error(                                         \
                ::test_framework::location(__FILE__, __LINE__) +              \
                " CHECK failed: " #condition);                                \
        }                                                                     \
    } while (false)

#define CHECK_THROWS_AS(expression, exceptionType)                            \
    do {                                                                      \
        bool caught = false;                                                  \
        try {                                                                 \
            (void)(expression);                                               \
        } catch (const exceptionType&) {                                      \
            caught = true;                                                    \
        } catch (...) {                                                       \
            throw std::runtime_error(                                         \
                ::test_framework::location(__FILE__, __LINE__) +              \
                " expected " #exceptionType " but another exception was thrown"); \
        }                                                                     \
        if (!caught) {                                                        \
            throw std::runtime_error(                                         \
                ::test_framework::location(__FILE__, __LINE__) +              \
                " expected exception " #exceptionType " from " #expression);  \
        }                                                                     \
    } while (false)

#define CHECK_THROWS(expression) CHECK_THROWS_AS(expression, std::exception)

#endif
