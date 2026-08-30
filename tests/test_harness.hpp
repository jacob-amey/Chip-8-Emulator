/**
 * @file test_harness.hpp
 * @brief Dependency-free test registration and assertions for deterministic core tests.
 */
#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace test {

struct Case {
    std::string name;
    std::function<void()> function;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

class Registrar {
public:
    Registrar(std::string name, std::function<void()> function) {
        registry().push_back({std::move(name), std::move(function)});
    }
};

class Failure : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

inline void check(const bool condition, const std::string_view expression,
                  const std::string_view file, const int line) {
    if (!condition) {
        std::ostringstream message;
        message << file << ':' << line << ": check failed: " << expression;
        throw Failure(message.str());
    }
}

template <typename Expected, typename Callable>
void check_throws_as(Callable&& callable, const std::string_view expression,
                     const std::string_view file, const int line) {
    try {
        std::forward<Callable>(callable)();
    } catch (const Expected&) {
        return;
    } catch (const std::exception& error) {
        std::ostringstream message;
        message << file << ':' << line << ": " << expression
                << " threw the wrong exception: " << error.what();
        throw Failure(message.str());
    }
    std::ostringstream message;
    message << file << ':' << line << ": " << expression << " did not throw";
    throw Failure(message.str());
}

} // namespace test

#define CHIP8_TEST_CONCAT_INNER(left, right) left##right
#define CHIP8_TEST_CONCAT(left, right) CHIP8_TEST_CONCAT_INNER(left, right)
#define TEST_CASE(name)                                                                            \
    static void CHIP8_TEST_CONCAT(test_function_, __LINE__)();                                     \
    static ::test::Registrar CHIP8_TEST_CONCAT(test_registrar_, __LINE__)(                         \
        name, CHIP8_TEST_CONCAT(test_function_, __LINE__));                                        \
    static void CHIP8_TEST_CONCAT(test_function_, __LINE__)()
#define CHECK(expression)                                                                          \
    ::test::check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
#define CHECK_THROWS_AS(expression, exception_type)                                                \
    ::test::check_throws_as<exception_type>([&] { static_cast<void>(expression); }, #expression,   \
                                            __FILE__, __LINE__)
