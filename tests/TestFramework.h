// TestFramework.h - a deliberately tiny, dependency-free unit-test helper.
//
//   TEST_CASE("name") { CHECK(expr); CHECK_EQ(a, b); CHECK_THROWS(expr); }
//
// Each test executable links tests/test_main.cpp, which runs every
// registered case and returns a non-zero exit code if any check failed, so
// CTest reports the failure.
#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    const char* name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline int& checkCount() {
    static int checks = 0;
    return checks;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) { registry().push_back(TestCase{name, fn}); }
};

inline void reportFailure(const char* file, int line, const std::string& message) {
    ++failureCount();
    std::cerr << "    FAILED " << file << ":" << line << "  " << message << "\n";
}

}  // namespace testfw

#define TESTFW_CONCAT2(a, b) a##b
#define TESTFW_CONCAT(a, b) TESTFW_CONCAT2(a, b)

#define TEST_CASE(name)                                                         \
    static void TESTFW_CONCAT(testfw_case_, __LINE__)();                        \
    static testfw::Registrar TESTFW_CONCAT(testfw_reg_, __LINE__)(              \
        name, &TESTFW_CONCAT(testfw_case_, __LINE__));                          \
    static void TESTFW_CONCAT(testfw_case_, __LINE__)()

#define CHECK(expr)                                                             \
    do {                                                                        \
        ++testfw::checkCount();                                                 \
        if (!(expr)) testfw::reportFailure(__FILE__, __LINE__, "CHECK(" #expr ")"); \
    } while (0)

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        ++testfw::checkCount();                                                 \
        const auto& testfw_a = (actual);                                        \
        const auto& testfw_e = (expected);                                      \
        if (!(testfw_a == testfw_e)) {                                          \
            std::ostringstream testfw_os;                                       \
            testfw_os << "CHECK_EQ(" #actual ", " #expected ")  got: " << testfw_a \
                      << "  expected: " << testfw_e;                            \
            testfw::reportFailure(__FILE__, __LINE__, testfw_os.str());         \
        }                                                                       \
    } while (0)

#define CHECK_THROWS(expr)                                                      \
    do {                                                                        \
        ++testfw::checkCount();                                                 \
        bool testfw_threw = false;                                              \
        try { (void)(expr); } catch (...) { testfw_threw = true; }              \
        if (!testfw_threw)                                                      \
            testfw::reportFailure(__FILE__, __LINE__, "CHECK_THROWS(" #expr ")"); \
    } while (0)
