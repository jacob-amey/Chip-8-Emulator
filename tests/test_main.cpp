/** @file test_main.cpp */
#include "test_harness.hpp"

#include <cstddef>
#include <exception>
#include <iostream>

int main() {
    std::size_t passed = 0U;
    for (const auto& test_case : test::registry()) {
        try {
            test_case.function();
            ++passed;
            std::cout << "[PASS] " << test_case.name << '\n';
        } catch (const std::exception& error) {
            std::cerr << "[FAIL] " << test_case.name << "\n       " << error.what() << '\n';
        } catch (...) {
            std::cerr << "[FAIL] " << test_case.name << "\n       unknown exception\n";
        }
    }
    std::cout << passed << '/' << test::registry().size() << " tests passed\n";
    return passed == test::registry().size() ? 0 : 1;
}
