#include "test_framework.hpp"

#include <exception>
#include <iostream>

int main() {
    std::size_t passed = 0;
    std::size_t failed = 0;

    for (const auto& test : test_framework::registry()) {
        try {
            test.function();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": unknown exception\n";
        }
    }

    std::cout << "\n=== TESTS: " << passed << " passed, " << failed
              << " failed, " << test_framework::registry().size() << " total ===\n";
    return failed == 0 ? 0 : 1;
}
